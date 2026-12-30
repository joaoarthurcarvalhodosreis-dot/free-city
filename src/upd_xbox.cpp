// Free City v1.1.3 -- transporte HTTPS do atualizador. Ver upd_transport.h.
//
// BearSSL 0.6 vendorizado em src/bearssl/ (subconjunto cliente TLS 1.2;
// ver src/bearssl/README-FREECITY.md). Sem malloc em nenhum caminho: o
// BearSSL e allocation-free por desenho e aqui contextos/buffers sao
// estaticos, entao no Xbox isto roda na thread crua do kernel do
// atualizador (sem TLS/CRT): NetDll direto, XeCryptRandom como fonte de
// entropia (br_prng_seeder_system proprio, abaixo), KeQuerySystemTime
// para a data de validacao e xex_timebase() para o prazo. Nada de
// snprintf/strtok/fopen; formatacao e parsing sao feitos a mao.
//
// Validacao: cadeia X.509 (br_x509_minimal) contra as raizes de
// src/upd_anchors.h + hostname (SAN/CN) -- obrigatoria, sem fallback
// inseguro. Suites: somente ECDHE (RSA ou ECDSA) com ChaCha20-Poly1305
// ou AES-GCM; curvas X25519/secp256r1/secp384r1; TLS 1.2 apenas.
//
// Relogio: se a data do sistema for anterior a 2026 (console com relogio
// zerado/atrasado) ou posterior a 2040, a validacao usa a data de
// referencia embutida UPD_REF_DATE (2026-12-28). Isso mantem a checagem
// de validade util sem travar o update num console com a data errada;
// o preco e que, com o relogio errado, um certificado ja expirado na
// data real mas valido na referencia passaria -- a cadeia e o hostname
// continuam sendo verificados sempre.
#include "upd_transport.h"

#if defined(HOST_TEST)
#define UPD_POSIX 1
#include <cerrno>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#else
// Xbox: net.h antes de qualquer header newlib (fd_set/timeval colidem
// com sys/select.h, como em lan_net.cpp). memcpy/memset/memcmp sao
// declarados a mao; sao funcoes puras, sem estado de CRT.
#ifndef _Static_assert
#define _Static_assert static_assert
#endif
#include <xbox360/xam/net.h>
#include <xbox360/xboxkrnl.h> // KeQuerySystemTime, XeCryptRandom
extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern "C" int memcmp(const void *, const void *, __SIZE_TYPE__);
extern "C" uint64_t xex_timebase(void); // runtime/sys.c, 49.875 MHz
#endif

extern "C" {
#include <bearssl.h>
}
#ifdef UPD_ANCHORS_HEADER
#include UPD_ANCHORS_HEADER // teste local: ancora injetada na compilacao
#else
#include "upd_anchors.h"
#endif

namespace {

// ------------------------------------------------------------------ utils
int slen(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}
char lower_c(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
bool seq_ci(const char *a, const char *b) {
    int i = 0;
    while (a[i] && lower_c(a[i]) == lower_c(b[i])) i++;
    return a[i] == b[i];
}
bool starts_with_ci(const char *s, const char *prefix) {
    int i = 0;
    while (prefix[i]) {
        if (lower_c(s[i]) != lower_c(prefix[i])) return false;
        i++;
    }
    return true;
}

// Acumulador de texto com teto (requisicao HTTP e mensagens de erro),
// sem snprintf.
struct TextBuf {
    char *buf;
    int cap;
    int len;
    bool overflow;
    void init(char *b, int c) {
        buf = b; cap = c; len = 0; overflow = false;
        if (cap > 0) buf[0] = 0;
    }
    void add(const char *s) {
        for (int i = 0; s[i]; i++) add_c(s[i]);
    }
    void add_c(char c) {
        if (len + 1 >= cap) { overflow = true; return; }
        buf[len++] = c;
        buf[len] = 0;
    }
    void add_uint(unsigned long long v) {
        char tmp[24];
        int n = 0;
        if (v == 0) tmp[n++] = '0';
        while (v > 0) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
        while (n > 0) add_c(tmp[--n]);
    }
    void add_int(long long v) {
        if (v < 0) { add_c('-'); add_uint((unsigned long long)(-v)); }
        else add_uint((unsigned long long)v);
    }
};

struct Ctx {
    volatile int *cancel;
    volatile long long *progress;
    char *err;
    int errcap;
    uint64_t deadline_ms; // relogio monotonico
    long long delivered;  // bytes do corpo entregues ao sink
    const char *host;     // host da requisicao atual (diagnostico)
};

void set_err(Ctx &ctx, const char *msg) {
    if (!ctx.err || ctx.errcap <= 0) return;
    TextBuf t;
    t.init(ctx.err, ctx.errcap);
    t.add(msg);
}
void set_err_code(Ctx &ctx, const char *msg, long long code) {
    if (!ctx.err || ctx.errcap <= 0) return;
    TextBuf t;
    t.init(ctx.err, ctx.errcap);
    t.add(msg);
    t.add(" (codigo ");
    t.add_int(code);
    t.add_c(')');
}
void set_err_host(Ctx &ctx, const char *msg, const char *host) {
    if (!ctx.err || ctx.errcap <= 0) return;
    TextBuf t;
    t.init(ctx.err, ctx.errcap);
    t.add(msg);
    t.add_c(' ');
    t.add(host);
}

// ------------------------------------------------------------- plataforma
uint64_t now_ms() {
#ifdef UPD_POSIX
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)(ts.tv_nsec / 1000000);
#else
    return xex_timebase() / 49875ull; // 49.875 MHz -> ms
#endif
}

// -1 = cancelado, -2 = prazo esgotado, senao ms restantes (>0).
int check_alive(Ctx &ctx, const char *stage) {
    if (ctx.cancel && *ctx.cancel) {
        set_err(ctx, "download cancelado");
        return -1;
    }
    uint64_t now = now_ms();
    if (now >= ctx.deadline_ms) {
        set_err_host(ctx, "tempo esgotado em", stage);
        return -2;
    }
    uint64_t left = ctx.deadline_ms - now;
    return left > 3600000ull ? 3600000 : (int)left;
}

bool fill_random(uint8_t *buf, int len) {
#ifdef UPD_POSIX
    int got = 0;
    while (got < len) {
        ssize_t n = getrandom(buf + got, (size_t)(len - got), 0);
        if (n > 0) { got += (int)n; continue; }
        if (n < 0 && errno == EINTR) continue;
        break;
    }
    if (got == len) return true;
    int f = open("/dev/urandom", O_RDONLY);
    if (f < 0) return false;
    got = 0;
    while (got < len) {
        ssize_t n = read(f, buf + got, (size_t)(len - got));
        if (n > 0) { got += (int)n; continue; }
        if (n < 0 && errno == EINTR) continue;
        break;
    }
    close(f);
    return got == len;
#else
    XeCryptRandom(buf, (ULONG)len);
    return true;
#endif
}

// Segundos Unix do relogio do sistema (UTC); pode vir absurdo no Xbox.
long long system_unix_seconds() {
#ifdef UPD_POSIX
    return (long long)time(NULL);
#else
    LARGE_INTEGER ft;
    ft.QuadPart = 0;
    KeQuerySystemTime(&ft); // 100 ns desde 1601-01-01 UTC
    return (long long)(ft.QuadPart / 10000000ll) - 11644473600ll;
#endif
}

struct Sock {
    long long h; // -1 = fechado
};

#ifdef UPD_POSIX
bool plat_wait(Sock s, bool for_write, int ms) {
    struct pollfd pfd;
    pfd.fd = (int)s.h;
    pfd.events = for_write ? POLLOUT : POLLIN;
    pfd.revents = 0;
    int r;
    do { r = poll(&pfd, 1, ms); } while (r < 0 && errno == EINTR);
    return r > 0 && (pfd.revents & (pfd.events | POLLERR | POLLHUP)) != 0;
}
void plat_close(Sock &s) {
    if (s.h >= 0) close((int)s.h);
    s.h = -1;
}
// >0 enviado, 0 would-block, -1 erro (oserr)
int plat_send(Sock s, const uint8_t *buf, int len, int &oserr) {
    ssize_t n = send((int)s.h, buf, (size_t)len, MSG_NOSIGNAL);
    if (n > 0) return (int)n;
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return 0;
    oserr = errno;
    return -1;
}
// >0 recebido, 0 would-block, -2 EOF, -1 erro (oserr)
int plat_recv(Sock s, uint8_t *buf, int cap, int &oserr) {
    ssize_t n = recv((int)s.h, buf, (size_t)cap, 0);
    if (n > 0) return (int)n;
    if (n == 0) return -2;
    if (errno == EAGAIN || errno == EWOULDBLOCK) return 0;
    oserr = errno;
    return -1;
}
#else
void xbox_fill_addr(sockaddr_in &addr, uint32_t ip, uint16_t port) {
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    uint8_t *p = (uint8_t *)&addr.sin_port;
    p[0] = (uint8_t)(port >> 8); p[1] = (uint8_t)port;
    uint8_t *a = (uint8_t *)&addr.sin_addr.s_addr;
    a[0] = (uint8_t)(ip >> 24); a[1] = (uint8_t)(ip >> 16);
    a[2] = (uint8_t)(ip >> 8);  a[3] = (uint8_t)ip;
}
volatile int g_net_started = 0;
void xbox_ensure_net() {
    if (g_net_started) return;
    XNetStartupParams params;
    memset(&params, 0, sizeof(params));
    params.cfgSizeOfStruct = (BYTE)sizeof(params);
    params.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
    if (NetDll_XNetStartup(XNCALLER_TITLE, &params) != 0)
        NetDll_XNetStartup(XNCALLER_TITLE, NULL);
    WSADATA wsa;
    memset(&wsa, 0, sizeof(wsa));
    NetDll_WSAStartup(XNCALLER_TITLE, 0x0202, &wsa);
    g_net_started = 1;
}
// Socket nao-bloqueante liberado para a internet: SO_INSECURE (melhor
// esforco, depende do privilegio do XEX) e SO_LAN_ONLY desligado --
// sem isso o console so fala com a LAN e o GitHub e inalcancavel.
Sock xbox_socket(int type, int proto, int &oserr) {
    xbox_ensure_net();
    SOCKET s = NetDll_socket(XNCALLER_TITLE, AF_INET, type, proto);
    if (s == INVALID_SOCKET) {
        oserr = NetDll_WSAGetLastError(XNCALLER_TITLE);
        Sock bad = {-1};
        return bad;
    }
    int one = 1, zero = 0;
    NetDll_setsockopt(XNCALLER_TITLE, s, SOL_SOCKET, SO_INSECURE,
                      (PCSTR)&one, sizeof(one));
    NetDll_setsockopt(XNCALLER_TITLE, s, SOL_SOCKET, SO_LAN_ONLY,
                      (PCSTR)&zero, sizeof(zero));
    ULONG nb = 1;
    NetDll_ioctlsocket(XNCALLER_TITLE, s, FIONBIO, &nb);
    Sock out = {(long long)s};
    return out;
}
bool plat_wait(Sock s, bool for_write, int ms) {
    fd_set set;
    memset(&set, 0, sizeof(set));
    set.fd_count = 1;
    set.fd_array[0] = (SOCKET)s.h;
    timeval tv;
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    int r = NetDll_select(XNCALLER_TITLE, 0, for_write ? NULL : &set,
                          for_write ? &set : NULL, NULL, &tv);
    return r > 0;
}
void plat_close(Sock &s) {
    if (s.h >= 0) NetDll_closesocket(XNCALLER_TITLE, (SOCKET)s.h);
    s.h = -1;
}
int plat_send(Sock s, const uint8_t *buf, int len, int &oserr) {
    int n = NetDll_send(XNCALLER_TITLE, (SOCKET)s.h, (PCSTR)buf, len, 0);
    if (n > 0) return n;
    oserr = NetDll_WSAGetLastError(XNCALLER_TITLE);
    if (n == SOCKET_ERROR && oserr == 10035) return 0; // WSAEWOULDBLOCK
    return -1;
}
int plat_recv(Sock s, uint8_t *buf, int cap, int &oserr) {
    int n = NetDll_recv(XNCALLER_TITLE, (SOCKET)s.h, (PCHAR)buf, cap, 0);
    if (n > 0) return n;
    if (n == 0) return -2;
    oserr = NetDll_WSAGetLastError(XNCALLER_TITLE);
    if (oserr == 10035) return 0;
    return -1;
}
#endif

bool parse_ipv4(const char *s, uint32_t &ip) {
    uint32_t out = 0;
    const char *p = s;
    for (int part = 0; part < 4; part++) {
        if (*p < '0' || *p > '9') return false;
        int v = 0, digits = 0;
        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            if (v > 255 || ++digits > 3) return false;
            p++;
        }
        out = (out << 8) | (uint32_t)v;
        if (part < 3) {
            if (*p != '.') return false;
            p++;
        }
    }
    if (*p != 0) return false;
    ip = out;
    return true;
}

// -------------------------------------------------------------------- DNS
#ifndef UPD_POSIX
// DNS A manual sobre UDP (o SDK nao expoe resolver), mesmo formato de
// onl_dns_* em online.h -- duplicado aqui porque online.h puxa <cstdio>,
// que colide com net.h. Consulta 8.8.8.8 e, se falhar, 1.1.1.1; coleta
// ate 4 enderecos A.
int dns_build_query(uint8_t *buf, int cap, uint16_t id, const char *name) {
    if (cap < 32) return 0;
    memset(buf, 0, 12);
    buf[0] = (uint8_t)(id >> 8); buf[1] = (uint8_t)id;
    buf[2] = 0x01; // RD
    buf[5] = 1;    // QDCOUNT
    int n = 12;
    const char *p = name;
    while (*p) {
        int len = 0;
        while (p[len] && p[len] != '.') len++;
        if (len <= 0 || len > 63 || n + len + 6 > cap) return 0;
        buf[n++] = (uint8_t)len;
        memcpy(buf + n, p, (size_t)len);
        n += len;
        p += len + (p[len] == '.' ? 1 : 0);
    }
    buf[n++] = 0;
    buf[n++] = 0; buf[n++] = 1; // QTYPE A
    buf[n++] = 0; buf[n++] = 1; // QCLASS IN
    return n;
}
int dns_skip_name(const uint8_t *buf, int len, int off) {
    while (off < len) {
        uint8_t l = buf[off];
        if (l == 0) return off + 1;
        if ((l & 0xC0) == 0xC0) return off + 2 <= len ? off + 2 : -1;
        if (l > 63 || off + 1 + l > len) return -1;
        off += 1 + l;
    }
    return -1;
}
int dns_parse_a(const uint8_t *buf, int len, uint16_t id, uint32_t *ips,
                int max_ips) {
    if (len < 12) return 0;
    if (buf[0] != (uint8_t)(id >> 8) || buf[1] != (uint8_t)id) return 0;
    if (!(buf[2] & 0x80)) return 0;
    if ((buf[3] & 0x0F) != 0) return 0;
    int qd = (buf[4] << 8) | buf[5];
    int an = (buf[6] << 8) | buf[7];
    int off = 12;
    for (int i = 0; i < qd; i++) {
        off = dns_skip_name(buf, len, off);
        if (off < 0 || off + 4 > len) return 0;
        off += 4;
    }
    int found = 0;
    for (int i = 0; i < an && found < max_ips; i++) {
        off = dns_skip_name(buf, len, off);
        if (off < 0 || off + 10 > len) break;
        int type = (buf[off] << 8) | buf[off + 1];
        int rdlen = (buf[off + 8] << 8) | buf[off + 9];
        off += 10;
        if (off + rdlen > len) break;
        if (type == 1 && rdlen == 4) {
            uint32_t ip = ((uint32_t)buf[off] << 24) |
                          ((uint32_t)buf[off + 1] << 16) |
                          ((uint32_t)buf[off + 2] << 8) | (uint32_t)buf[off + 3];
            if (ip != 0) ips[found++] = ip;
        }
        off += rdlen;
    }
    return found;
}
bool dns_query_server(Ctx &ctx, uint32_t server, const char *host,
                      uint32_t *ips, int max_ips, int &found) {
    int oserr = 0;
    Sock s = xbox_socket(SOCK_DGRAM, IPPROTO_UDP, oserr);
    if (s.h < 0) return false;
    uint8_t rnd[2];
    fill_random(rnd, 2);
    uint16_t id = (uint16_t)((rnd[0] << 8) | rnd[1]);
    static uint8_t query[320];
    static uint8_t resp[1024];
    int qlen = dns_build_query(query, (int)sizeof(query), id, host);
    bool ok = false;
    if (qlen > 0) {
        sockaddr_in addr;
        xbox_fill_addr(addr, server, 53);
        // Ate 3 tentativas de 2 s (respeitando cancel/prazo global).
        for (int attempt = 0; attempt < 3 && !ok; attempt++) {
            int left = check_alive(ctx, "DNS");
            if (left < 0) break;
            NetDll_sendto(XNCALLER_TITLE, (SOCKET)s.h, (PCSTR)query, qlen, 0,
                          (const sockaddr *)&addr, sizeof(addr));
            uint64_t wait_until = now_ms() + 2000;
            while (!ok) {
                int slice = check_alive(ctx, "DNS");
                if (slice < 0) break;
                uint64_t now = now_ms();
                if (now >= wait_until) break;
                int ms = (int)(wait_until - now);
                if (ms > slice) ms = slice;
                if (ms > 200) ms = 200;
                if (!plat_wait(s, false, ms)) continue;
                sockaddr_in from;
                INT flen = sizeof(from);
                memset(&from, 0, sizeof(from));
                int n = NetDll_recvfrom(XNCALLER_TITLE, (SOCKET)s.h,
                                        (PCHAR)resp, (int)sizeof(resp), 0,
                                        (sockaddr *)&from, &flen);
                if (n <= 0) continue;
                found = dns_parse_a(resp, n, id, ips, max_ips);
                ok = found > 0;
            }
        }
    }
    plat_close(s);
    return ok;
}
#endif // !UPD_POSIX

// Resolve host -> ate 4 IPv4 (ordem do host). Retorna a quantidade.
int resolve_host(Ctx &ctx, const char *host, uint32_t *ips, int max_ips) {
    uint32_t literal;
    if (parse_ipv4(host, literal)) {
        ips[0] = literal;
        return 1;
    }
#ifdef UPD_POSIX
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo *res = NULL;
    if (getaddrinfo(host, NULL, &hints, &res) != 0 || !res) {
        set_err_host(ctx, "nao consegui resolver o host", host);
        return 0;
    }
    int found = 0;
    for (struct addrinfo *ai = res; ai && found < max_ips; ai = ai->ai_next) {
        const struct sockaddr_in *sin =
            (const struct sockaddr_in *)ai->ai_addr;
        const uint8_t *a = (const uint8_t *)&sin->sin_addr.s_addr;
        uint32_t ip = ((uint32_t)a[0] << 24) | ((uint32_t)a[1] << 16) |
                      ((uint32_t)a[2] << 8) | (uint32_t)a[3];
        bool dup = false;
        for (int i = 0; i < found; i++) dup = dup || ips[i] == ip;
        if (!dup && ip != 0) ips[found++] = ip;
    }
    freeaddrinfo(res);
    if (found == 0) set_err_host(ctx, "nao consegui resolver o host", host);
    return found;
#else
    int found = 0;
    if (dns_query_server(ctx, 0x08080808u, host, ips, max_ips, found))
        return found;
    if (ctx.cancel && *ctx.cancel) return 0;
    if (dns_query_server(ctx, 0x01010101u, host, ips, max_ips, found))
        return found;
    if (!(ctx.cancel && *ctx.cancel) && now_ms() < ctx.deadline_ms)
        set_err_host(ctx, "nao consegui resolver o host (DNS)", host);
    return 0;
#endif
}

bool connect_one(Ctx &ctx, uint32_t ip, uint16_t port, Sock &out,
                 int &oserr) {
    out.h = -1;
    oserr = 0;
#ifdef UPD_POSIX
    int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd < 0) { oserr = errno; return false; }
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    Sock s = {fd};
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    uint8_t *a = (uint8_t *)&addr.sin_addr.s_addr;
    a[0] = (uint8_t)(ip >> 24); a[1] = (uint8_t)(ip >> 16);
    a[2] = (uint8_t)(ip >> 8);  a[3] = (uint8_t)ip;
    uint8_t *p = (uint8_t *)&addr.sin_port;
    p[0] = (uint8_t)(port >> 8); p[1] = (uint8_t)port;
    int r = connect(fd, (struct sockaddr *)&addr, sizeof(addr));
    if (r != 0 && errno != EINPROGRESS) {
        oserr = errno;
        plat_close(s);
        return false;
    }
    if (r != 0) {
        for (;;) {
            int left = check_alive(ctx, "conexao");
            if (left < 0) { plat_close(s); return false; }
            if (plat_wait(s, true, left > 200 ? 200 : left)) break;
        }
        int err = 0;
        socklen_t elen = sizeof(err);
        if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &elen) != 0 ||
            err != 0) {
            oserr = err ? err : errno;
            plat_close(s);
            return false;
        }
    }
    out = s;
    return true;
#else
    Sock s = xbox_socket(SOCK_STREAM, IPPROTO_TCP, oserr);
    if (s.h < 0) return false;
    sockaddr_in addr;
    xbox_fill_addr(addr, ip, port);
    int r = NetDll_connect(XNCALLER_TITLE, (SOCKET)s.h,
                           (const sockaddr *)&addr, sizeof(addr));
    if (r == SOCKET_ERROR) {
        int err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        if (err != 10035) { // nao e WSAEWOULDBLOCK: falha de verdade
            oserr = err;
            plat_close(s);
            return false;
        }
        for (;;) {
            int left = check_alive(ctx, "conexao");
            if (left < 0) { plat_close(s); return false; }
            if (plat_wait(s, true, left > 200 ? 200 : left)) break;
        }
        // SO_ERROR e recusado neste console (ver net.h): um segundo
        // connect responde WSAEISCONN (10056) se o primeiro deu certo.
        r = NetDll_connect(XNCALLER_TITLE, (SOCKET)s.h,
                           (const sockaddr *)&addr, sizeof(addr));
        if (r == SOCKET_ERROR) {
            int err2 = NetDll_WSAGetLastError(XNCALLER_TITLE);
            if (err2 != 10056 && err2 != 10035) {
                oserr = err2;
                plat_close(s);
                return false;
            }
        }
    }
    out = s;
    return true;
#endif
}

// -------------------------------------------------------------------- TLS
// Contextos estaticos (thread crua do kernel: sem malloc, pilha pequena).
// Uma chamada por vez -- ver guarda em upd_https_get.
br_ssl_client_context g_cc;
br_x509_minimal_context g_xc;
unsigned char g_iobuf[BR_SSL_BUFSIZE_BIDI];

// Data de referencia embutida (relogio do console errado): 2026-12-28.
const int UPD_REF_YEAR = 2026, UPD_REF_MONTH = 12, UPD_REF_DAY = 28;

// Dias desde 1970-01-01 (algoritmo civil de H. Hinnant).
long long days_from_civil(int y, int m, int d) {
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u +
                   (unsigned)d - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097ll + (long long)doe - 719468ll;
}

// Ano civil de um dia Unix (so o ano interessa para a guarda do relogio).
int year_from_unix_days(long long days) {
    long long z = days + 719468ll;
    long long era = (z >= 0 ? z : z - 146096ll) / 146097ll;
    unsigned doe = (unsigned)(z - era * 146097ll);
    unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    long long y = (long long)yoe + era * 400ll;
    // Jan/Fev pertencem ao ano seguinte no algoritmo; sem o mes, o ano
    // pode sair 1 menor em Jan/Fev -- irrelevante para a guarda (<2026
    // ou >2040) com folga de meses.
    return (int)y;
}

// v1.1.5: ECDSA/EC na implementacao i15/m15 (membros de 15
// bits em palavras de 32). No Xbox real a v1.1.4 passou SHA256/
// HASH-SKE/ECDSA-P256(70B)/SIG72 mas FALHOU o SIG71 (r de 33
// bytes com zero a esquerda, s de 32) e o handshake com o
// GitHub caiu no codigo 27 quando a assinatura vinha de 71
// bytes: o caminho i31/m31 (membros de 31 bits, produtos de
// 64 bits) nao e confiavel no Xenon para todos os valores.
// i15 evita produtos largos. Validacao intacta.
// v1.1.3: impl EC estatica (sem inicializacao
// dinamica de C++ nem dispatch do ec_all_m31; no console o SKE
// falhava com 27 mesmo com autoteste OK). Handshake restrito a secp256r1 + SHA-256. No Xbox real a
// v1.1.1 validou o certificado mas falhou a assinatura ECDSA do
// ServerKeyExchange (codigo 27) com o perfil largo (X25519/P-384/
// SHA-384 negociaveis). O caminho P-256+SHA-256 e o mesmo que valida
// a folha do certificado; restringir tira as variaveis nao provadas
// no console. A validacao X.509 continua com todas as curvas (a
// cadeia do GitHub tem intermediario/raiz P-384).
char g_tls_info[96] = "";
void tls_setup(const char *host) {
    static const uint16_t suites[] = {
        BR_TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256,
        BR_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256,
        BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,
        BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,
    };
    static const struct { int id; const br_hash_class *hc; } hashes[] = {
        {br_sha1_ID, &br_sha1_vtable},
        {br_sha224_ID, &br_sha224_vtable},
        {br_sha256_ID, &br_sha256_vtable},
        {br_sha384_ID, &br_sha384_vtable},
        {br_sha512_ID, &br_sha512_vtable},
    };
    br_ssl_client_zero(&g_cc);
    br_ssl_engine_set_versions(&g_cc.eng, BR_TLS12, BR_TLS12);
    br_x509_minimal_init(&g_xc, &br_sha256_vtable, UPD_ANCHORS,
                         UPD_ANCHORS_NUM);
    // Data de validacao: relogio do sistema, com referencia embutida se
    // ele estiver anterior a 2026 ou posterior a 2040 (ver cabecalho).
    long long unix_sec = system_unix_seconds();
    long long unix_days = unix_sec / 86400ll;
    if (unix_sec < 0 && unix_sec % 86400ll != 0) unix_days--;
    int year = year_from_unix_days(unix_days);
    uint32_t days, seconds;
    if (year < 2026 || year > 2040) {
        days = (uint32_t)(days_from_civil(UPD_REF_YEAR, UPD_REF_MONTH,
                                          UPD_REF_DAY) + 719528ll);
        seconds = 0;
    } else {
        // BearSSL conta dias desde 0000-01-01: 719528 dias ate 1970-01-01.
        days = (uint32_t)(unix_days + 719528ll);
        seconds = (uint32_t)(unix_sec - unix_days * 86400ll);
    }
    br_x509_minimal_set_time(&g_xc, days, seconds);

    br_ssl_engine_set_suites(&g_cc.eng, suites,
                             sizeof(suites) / sizeof(suites[0]));
    // Implementacoes portaveis explicitas (nada de "default", que no
    // host escolheria AES-NI/SSE2 e no Xbox outro caminho): host e
    // console rodam exatamente o mesmo codigo criptografico.
    br_ssl_engine_set_rsavrfy(&g_cc.eng, &br_rsa_i31_pkcs1_vrfy);
    br_ssl_engine_set_ec(&g_cc.eng, &br_ec_p256_m15);
    br_ssl_engine_set_ecdsa(&g_cc.eng, &br_ecdsa_i15_vrfy_asn1);
    br_x509_minimal_set_rsa(&g_xc, &br_rsa_i31_pkcs1_vrfy);
    br_x509_minimal_set_ecdsa(&g_xc, &br_ec_all_m15,
                              &br_ecdsa_i15_vrfy_asn1);
    for (unsigned i = 0; i < sizeof(hashes) / sizeof(hashes[0]); i++)
        br_x509_minimal_set_hash(&g_xc, hashes[i].id, hashes[i].hc);
    // Motor: so SHA-256 (sigalg do SKE e PRF ficam no caminho provado).
    br_ssl_engine_set_hash(&g_cc.eng, br_sha256_ID, &br_sha256_vtable);
    br_ssl_engine_set_x509(&g_cc.eng, &g_xc.vtable);
    br_ssl_engine_set_prf_sha256(&g_cc.eng, &br_tls12_sha256_prf);
    br_ssl_engine_set_prf_sha384(&g_cc.eng, &br_tls12_sha384_prf);
    br_ssl_engine_set_gcm(&g_cc.eng, &br_sslrec_in_gcm_vtable,
                          &br_sslrec_out_gcm_vtable);
    br_ssl_engine_set_aes_ctr(&g_cc.eng, &br_aes_ct_ctr_vtable);
    br_ssl_engine_set_ghash(&g_cc.eng, &br_ghash_ctmul);
    br_ssl_engine_set_chapol(&g_cc.eng, &br_sslrec_in_chapol_vtable,
                             &br_sslrec_out_chapol_vtable);
    br_ssl_engine_set_chacha20(&g_cc.eng, &br_chacha20_ct_run);
    br_ssl_engine_set_poly1305(&g_cc.eng, &br_poly1305_ctmul_run);
    br_ssl_engine_set_buffer(&g_cc.eng, g_iobuf, sizeof(g_iobuf), 1);
    br_ssl_client_reset(&g_cc, host, 0); // SNI + hostname da validacao
}

const char *tls_error_text(int e) {
    switch (e) {
    case BR_ERR_X509_NOT_TRUSTED:
        return "certificado nao confiavel (cadeia fora das raizes)";
    case BR_ERR_X509_BAD_SERVER_NAME:
        return "certificado nao corresponde ao host";
    case BR_ERR_X509_EXPIRED:
        return "certificado expirado ou ainda nao valido";
    case BR_ERR_X509_BAD_SIGNATURE:
        return "assinatura do certificado invalida";
    case BR_ERR_BAD_SIGNATURE:
        return "assinatura TLS invalida";
    case BR_ERR_NO_RANDOM:
        return "sem fonte de entropia";
    case BR_ERR_RECV_FATAL_ALERT:
        return "servidor recusou o TLS (alerta fatal)";
    case BR_ERR_UNSUPPORTED_VERSION:
    case BR_ERR_BAD_VERSION:
        return "versao TLS nao suportada pelo servidor";
    case BR_ERR_BAD_CIPHER_SUITE:
        return "nenhuma cifra TLS em comum com o servidor";
    default:
        return "falha TLS";
    }
}

struct TlsConn {
    Sock sock;
    bool eof; // socket fechou / close_notify: fim do fluxo
};

bool tls_fail(Ctx &ctx, const char *stage) {
    // Diagnostico completo: etapa + host + codigo (ex.: "assinatura do
    // certificado invalida em handshake TLS com api.github.com
    // (codigo 52)"), para o teste no console dizer onde falhou.
    int e = br_ssl_engine_last_error(&g_cc.eng);
    TextBuf t;
    if (ctx.err && ctx.errcap > 0) {
        t.init(ctx.err, ctx.errcap);
        if (e == BR_ERR_OK) {
            t.add("conexao fechada");
        } else if (e >= BR_ERR_RECV_FATAL_ALERT &&
                   e < BR_ERR_RECV_FATAL_ALERT + 256) {
            t.add(tls_error_text(BR_ERR_RECV_FATAL_ALERT));
        } else {
            t.add(tls_error_text(e));
        }
        t.add(" em ");
        t.add(stage);
        if (ctx.host && ctx.host[0]) {
            t.add(" com ");
            t.add(ctx.host);
        }
        if (e != BR_ERR_OK) {
            t.add(" (codigo ");
            t.add_int(e >= BR_ERR_RECV_FATAL_ALERT &&
                              e < BR_ERR_RECV_FATAL_ALERT + 256
                          ? e - BR_ERR_RECV_FATAL_ALERT
                          : e);
            t.add_c(')');
        }
    }
    return false;
}

// Move registros pendentes entre o motor e o socket. Retorna false com
// erro ja descrito. `want` e a mascara de estados que encerra a espera
// (ex.: BR_SSL_SENDAPP no handshake, BR_SSL_RECVAPP na leitura).
bool tls_pump(Ctx &ctx, TlsConn &conn, unsigned want, const char *stage) {
    for (;;) {
        unsigned st = br_ssl_engine_current_state(&g_cc.eng);
        if (st & BR_SSL_CLOSED) {
            conn.eof = true;
            if (br_ssl_engine_last_error(&g_cc.eng) == BR_ERR_OK)
                return true; // close_notify limpo
            return tls_fail(ctx, stage);
        }
        // SENDREC primeiro: escoa o que o motor quer mandar (ex.: o
        // Finished do handshake) antes de entregar o estado pedido.
        if (st & BR_SSL_SENDREC) {
            size_t len = 0;
            unsigned char *buf = br_ssl_engine_sendrec_buf(&g_cc.eng, &len);
            int oserr = 0;
            int n = plat_send(conn.sock, buf, (int)len, oserr);
            if (n > 0) {
                br_ssl_engine_sendrec_ack(&g_cc.eng, (size_t)n);
                continue;
            }
            if (n < 0) {
                set_err_code(ctx, "falha ao enviar dados", oserr);
                return false;
            }
            int left = check_alive(ctx, stage);
            if (left < 0) return false;
            plat_wait(conn.sock, true, left > 200 ? 200 : left);
            continue;
        }
        if (st & want) return true;
        if (st & BR_SSL_RECVREC) {
            size_t len = 0;
            unsigned char *buf = br_ssl_engine_recvrec_buf(&g_cc.eng, &len);
            int oserr = 0;
            int n = plat_recv(conn.sock, buf, (int)len, oserr);
            if (n > 0) {
                br_ssl_engine_recvrec_ack(&g_cc.eng, (size_t)n);
                continue;
            }
            if (n == -2) { // EOF do socket sem close_notify
                conn.eof = true;
                return true; // quem chama decide se o corpo esta completo
            }
            if (n < 0) {
                set_err_code(ctx, "falha ao receber dados", oserr);
                return false;
            }
            int left = check_alive(ctx, stage);
            if (left < 0) return false;
            plat_wait(conn.sock, false, left > 200 ? 200 : left);
            continue;
        }
        // SENDAPP/RECVAPP sem ser o estado pedido: nao deveria acontecer
        // nos fluxos daqui; trata como erro de estado.
        set_err_host(ctx, "estado TLS inesperado em", stage);
        return false;
    }
}

bool tls_handshake(Ctx &ctx, TlsConn &conn) {
    if (!tls_pump(ctx, conn, BR_SSL_SENDAPP, "handshake TLS")) return false;
    if (conn.eof) {
        int e = br_ssl_engine_last_error(&g_cc.eng);
        if (e != BR_ERR_OK) return tls_fail(ctx, "handshake TLS");
        set_err(ctx, "servidor fechou a conexao no handshake TLS");
        return false;
    }
    return true;
}

bool tls_write_all(Ctx &ctx, TlsConn &conn, const uint8_t *data, int len) {
    int sent = 0;
    while (sent < len) {
        if (!tls_pump(ctx, conn, BR_SSL_SENDAPP, "envio da requisicao"))
            return false;
        if (conn.eof) return tls_fail(ctx, "envio da requisicao");
        size_t cap = 0;
        unsigned char *buf = br_ssl_engine_sendapp_buf(&g_cc.eng, &cap);
        int chunk = len - sent;
        if (chunk > (int)cap) chunk = (int)cap;
        memcpy(buf, data + sent, (size_t)chunk);
        br_ssl_engine_sendapp_ack(&g_cc.eng, (size_t)chunk);
        sent += chunk;
    }
    br_ssl_engine_flush(&g_cc.eng, 0);
    // Escoa o registro para o socket antes de esperar a resposta.
    return tls_pump(ctx, conn, BR_SSL_RECVREC | BR_SSL_RECVAPP,
                    "envio da requisicao") ||
           conn.eof;
}

// >0 bytes lidos, 0 = EOF (fluxo encerrado), -1 = erro descrito.
int tls_read(Ctx &ctx, TlsConn &conn, uint8_t *buf, int cap) {
    if (!tls_pump(ctx, conn, BR_SSL_RECVAPP, "recebimento")) return -1;
    unsigned st = br_ssl_engine_current_state(&g_cc.eng);
    if (st & BR_SSL_RECVAPP) {
        size_t len = 0;
        unsigned char *src = br_ssl_engine_recvapp_buf(&g_cc.eng, &len);
        int n = (int)len < cap ? (int)len : cap;
        memcpy(buf, src, (size_t)n);
        br_ssl_engine_recvapp_ack(&g_cc.eng, (size_t)n);
        return n;
    }
    return 0; // EOF
}

// -------------------------------------------------------------------- URL
struct Url {
    char host[256];
    uint16_t port;
    char path[1024]; // caminho + query, sempre comecando com '/'
};

bool url_char_ok(char c) {
    // ASCII imprimivel sem espacos nem caracteres que quebram a linha
    // da requisicao. %XX, &, =, +, ;, , etc. passam como vieram.
    return c > ' ' && c < 127 && c != '"' && c != '<' && c != '>' &&
           c != '\\' && c != '^' && c != '`' && c != '{' && c != '|' &&
           c != '}';
}

bool parse_url(Ctx &ctx, const char *url, Url &out) {
    if (!starts_with_ci(url, "https://")) {
        set_err(ctx, "URL nao e https://");
        return false;
    }
    const char *p = url + 8;
    int hi = 0;
    while (*p && *p != '/' && *p != ':' && *p != '?' && *p != '#') {
        char c = lower_c(*p);
        bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                  c == '-' || c == '.' || c == '_';
        if (!ok || hi >= (int)sizeof(out.host) - 1) {
            set_err(ctx, "host invalido na URL");
            return false;
        }
        out.host[hi++] = c;
        p++;
    }
    out.host[hi] = 0;
    if (hi == 0) {
        set_err(ctx, "URL sem host");
        return false;
    }
    out.port = 443;
    if (*p == ':') {
        p++;
        int v = 0, digits = 0;
        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            if (v > 65535 || ++digits > 5) {
                set_err(ctx, "porta invalida na URL");
                return false;
            }
            p++;
        }
        if (digits == 0 || v == 0) {
            set_err(ctx, "porta invalida na URL");
            return false;
        }
        out.port = (uint16_t)v;
    }
    int pi = 0;
    if (*p == 0 || *p == '#') {
        out.path[pi++] = '/';
    } else {
        if (*p == '?') out.path[pi++] = '/';
        while (*p && *p != '#') {
            if (!url_char_ok(*p) || pi >= (int)sizeof(out.path) - 1) {
                set_err(ctx, "caminho invalido ou longo demais na URL");
                return false;
            }
            out.path[pi++] = *p++;
        }
    }
    out.path[pi] = 0;
    return true;
}

// Location -> URL absoluta (absoluta, //host, /caminho, relativa, ?query).
bool resolve_redirect(Ctx &ctx, const Url &cur, const char *loc, char *out,
                      int cap) {
    TextBuf t;
    t.init(out, cap);
    if (starts_with_ci(loc, "https://") || starts_with_ci(loc, "http://")) {
        t.add(loc); // http:// e recusado depois, no parse_url
    } else if (loc[0] == '/' && loc[1] == '/') {
        t.add("https:");
        t.add(loc);
    } else {
        t.add("https://");
        t.add(cur.host);
        if (cur.port != 443) {
            t.add_c(':');
            t.add_uint(cur.port);
        }
        if (loc[0] == '/') {
            t.add(loc);
        } else if (loc[0] == '?') {
            // Mesmo caminho, query nova.
            for (int i = 0; cur.path[i] && cur.path[i] != '?'; i++)
                t.add_c(cur.path[i]);
            t.add(loc);
        } else {
            // Relativa ao diretorio do caminho atual.
            int last_slash = 0;
            for (int i = 0; cur.path[i] && cur.path[i] != '?'; i++)
                if (cur.path[i] == '/') last_slash = i;
            for (int i = 0; i <= last_slash; i++) t.add_c(cur.path[i]);
            t.add(loc);
        }
    }
    if (t.overflow) {
        set_err(ctx, "redirect longo demais");
        return false;
    }
    return true;
}

// ------------------------------------------------------------------- HTTP
uint8_t g_hdrbuf[16384];
uint8_t g_bodybuf[8192];
char g_reqbuf[2048];

struct BodySrc {
    TlsConn *conn;
    int stash_pos; // sobra do buffer de cabecalhos ja lida do TLS
    int stash_len;
    bool eof;
};

// >0 bytes, 0 = EOF, -1 = erro descrito.
int body_read(Ctx &ctx, BodySrc &src, uint8_t *buf, int cap) {
    if (src.stash_pos < src.stash_len) {
        int n = src.stash_len - src.stash_pos;
        if (n > cap) n = cap;
        memcpy(buf, g_hdrbuf + src.stash_pos, (size_t)n);
        src.stash_pos += n;
        return n;
    }
    if (src.eof) return 0;
    int n = tls_read(ctx, *src.conn, buf, cap);
    if (n == 0) src.eof = true;
    return n;
}

bool deliver(Ctx &ctx, UpdSink &sink, const uint8_t *buf, int len) {
    if (len <= 0) return true;
    if (!sink.write(buf, len)) {
        set_err(ctx, "o destino recusou os dados (memoria/disco?)");
        return false;
    }
    ctx.delivered += len;
    if (ctx.progress) *ctx.progress = ctx.delivered;
    return true;
}

// Le uma linha (terminada em \n, \r removido) do corpo. false = EOF/erro.
bool body_read_line(Ctx &ctx, BodySrc &src, char *line, int cap) {
    int n = 0;
    for (;;) {
        uint8_t c;
        int r = body_read(ctx, src, &c, 1);
        if (r < 0) return false;
        if (r == 0) {
            if (n == 0) return false;
            break;
        }
        if (c == '\n') break;
        if (n < cap - 1) line[n++] = (char)c;
    }
    while (n > 0 && line[n - 1] == '\r') n--;
    line[n] = 0;
    return true;
}

bool stream_body(Ctx &ctx, BodySrc &src, UpdSink &sink, bool chunked,
                 long long content_length) {
    if (chunked) {
        for (;;) {
            char line[64];
            if (!body_read_line(ctx, src, line, sizeof(line))) {
                if (ctx.err && ctx.err[0]) return false;
                set_err(ctx, "resposta chunked interrompida");
                return false;
            }
            long long size = 0;
            int i = 0, digits = 0;
            while (line[i]) {
                char c = lower_c(line[i]);
                int v;
                if (c >= '0' && c <= '9') v = c - '0';
                else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
                else break;
                size = size * 16 + v;
                if (size > (1ll << 40)) {
                    set_err(ctx, "chunk grande demais na resposta");
                    return false;
                }
                i++;
                digits++;
            }
            if (digits == 0) {
                set_err(ctx, "resposta chunked invalida");
                return false;
            }
            if (size == 0) {
                // Trailers ate a linha vazia (ou EOF).
                while (body_read_line(ctx, src, line, sizeof(line)) &&
                       line[0] != 0) {
                }
                return true;
            }
            long long left = size;
            while (left > 0) {
                int want = left > (long long)sizeof(g_bodybuf)
                               ? (int)sizeof(g_bodybuf)
                               : (int)left;
                int n = body_read(ctx, src, g_bodybuf, want);
                if (n < 0) return false;
                if (n == 0) {
                    set_err(ctx, "download interrompido no meio do corpo");
                    return false;
                }
                if (!deliver(ctx, sink, g_bodybuf, n)) return false;
                left -= n;
            }
            // CRLF depois de cada chunk.
            char crlf[8];
            if (!body_read_line(ctx, src, crlf, sizeof(crlf))) {
                set_err(ctx, "resposta chunked interrompida");
                return false;
            }
        }
    }
    if (content_length >= 0) {
        long long left = content_length;
        while (left > 0) {
            int want = left > (long long)sizeof(g_bodybuf)
                           ? (int)sizeof(g_bodybuf)
                           : (int)left;
            int n = body_read(ctx, src, g_bodybuf, want);
            if (n < 0) return false;
            if (n == 0) {
                set_err(ctx, "download interrompido no meio do corpo");
                return false;
            }
            if (!deliver(ctx, sink, g_bodybuf, n)) return false;
            left -= n;
        }
        return true;
    }
    // Sem Content-Length nem chunked: corpo ate o EOF (Connection:
    // close). O GitHub sempre manda um dos dois; aqui um fechamento
    // abrupto nao e detectavel como truncamento.
    for (;;) {
        int n = body_read(ctx, src, g_bodybuf, (int)sizeof(g_bodybuf));
        if (n < 0) return false;
        if (n == 0) return true;
        if (!deliver(ctx, sink, g_bodybuf, n)) return false;
    }
}

bool contains_ci(const char *hay, const char *needle) {
    int hn = slen(hay), nn = slen(needle);
    for (int i = 0; i + nn <= hn; i++) {
        int j = 0;
        while (j < nn && lower_c(hay[i + j]) == lower_c(needle[j])) j++;
        if (j == nn) return true;
    }
    return false;
}

// Uma requisicao (sem seguir redirect). Se for redirect, preenche
// redirect_url e retorna true com *is_redirect; se for 200, entrega o
// corpo ao sink. false = erro descrito.
bool http_get_once(Ctx &ctx, const Url &url, UpdSink &sink,
                   char *redirect_url, int redirect_cap, bool *is_redirect) {
    *is_redirect = false;
    ctx.host = url.host;
    uint32_t ips[4];
    int nips = resolve_host(ctx, url.host, ips, 4);
    if (nips == 0) return false;
    TlsConn conn;
    conn.sock.h = -1;
    conn.eof = false;
    int oserr = 0;
    bool connected = false;
    for (int i = 0; i < nips && !connected; i++)
        connected = connect_one(ctx, ips[i], url.port, conn.sock, oserr);
    if (!connected) {
        if (ctx.cancel && *ctx.cancel) {
            set_err(ctx, "download cancelado");
        } else if (now_ms() >= ctx.deadline_ms) {
            set_err_host(ctx, "tempo esgotado conectando em", url.host);
        } else {
            TextBuf t;
            if (ctx.err && ctx.errcap > 0) {
                t.init(ctx.err, ctx.errcap);
                t.add("nao consegui conectar em ");
                t.add(url.host);
                t.add(" (codigo ");
                t.add_int(oserr);
                t.add_c(')');
            }
        }
        return false;
    }

    bool ok = false;
    tls_setup(url.host);
    if (!tls_handshake(ctx, conn)) goto done;
    {
        br_ssl_session_parameters sp;
        br_ssl_engine_get_session_parameters(&g_cc.eng, &sp);
        TextBuf t; t.init(g_tls_info, (int)sizeof(g_tls_info));
        t.add("TLS1.2 cifra 0x"); 
        const char *hx = "0123456789abcdef";
        for (int i = 12; i >= 0; i -= 4) t.add_c(hx[(sp.cipher_suite >> i) & 15]);
        t.add(" curva "); t.add_int(br_ssl_engine_get_ecdhe_curve(&g_cc.eng));
    }
    {
        TextBuf t;
        t.init(g_reqbuf, (int)sizeof(g_reqbuf));
        t.add("GET ");
        t.add(url.path);
        t.add(" HTTP/1.1\r\nHost: ");
        t.add(url.host);
        if (url.port != 443) {
            t.add_c(':');
            t.add_uint(url.port);
        }
        t.add("\r\nUser-Agent: FreeCity/1.1.3\r\nAccept: ");
        t.add(seq_ci(url.host, "api.github.com")
                  ? "application/vnd.github+json"
                  : "*/*");
        t.add("\r\nConnection: close\r\n\r\n");
        if (t.overflow) {
            set_err(ctx, "requisicao longa demais");
            goto done;
        }
        if (!tls_write_all(ctx, conn, (const uint8_t *)g_reqbuf, t.len))
            goto done;
    }
    {
        // Cabecalhos ate a linha vazia; a sobra ja e corpo.
        int hdr_len = 0, body_off = -1;
        while (body_off < 0) {
            if (hdr_len >= (int)sizeof(g_hdrbuf)) {
                set_err(ctx, "cabecalhos da resposta grandes demais");
                goto done;
            }
            int n = tls_read(ctx, conn, g_hdrbuf + hdr_len,
                             (int)sizeof(g_hdrbuf) - hdr_len);
            if (n < 0) goto done;
            if (n == 0) {
                set_err_host(ctx, "resposta vazia ou incompleta de",
                             url.host);
                goto done;
            }
            hdr_len += n;
            for (int i = 0; i + 3 < hdr_len; i++) {
                if (g_hdrbuf[i] == '\r' && g_hdrbuf[i + 1] == '\n' &&
                    g_hdrbuf[i + 2] == '\r' && g_hdrbuf[i + 3] == '\n') {
                    body_off = i + 4;
                    break;
                }
            }
            if (body_off < 0) {
                for (int i = 0; i + 1 < hdr_len; i++) {
                    if (g_hdrbuf[i] == '\n' && g_hdrbuf[i + 1] == '\n') {
                        body_off = i + 2;
                        break;
                    }
                }
            }
        }
        // Status: "HTTP/1.x NNN ..."
        int status = 0;
        if (hdr_len < 12 || memcmp(g_hdrbuf, "HTTP/", 5) != 0) {
            set_err_host(ctx, "resposta nao e HTTP de", url.host);
            goto done;
        }
        {
            int i = 5;
            while (i < hdr_len && g_hdrbuf[i] != ' ') i++;
            i++;
            int digits = 0;
            while (i < hdr_len && g_hdrbuf[i] >= '0' && g_hdrbuf[i] <= '9') {
                status = status * 10 + (g_hdrbuf[i] - '0');
                i++;
                digits++;
            }
            if (digits != 3) {
                set_err_host(ctx, "status HTTP invalido de", url.host);
                goto done;
            }
        }
        long long content_length = -1;
        bool chunked = false;
        static char location[1024];
        location[0] = 0;
        {
            // Linhas de cabecalho (a primeira e o status).
            int pos = 0;
            bool first = true;
            while (pos < body_off) {
                int eol = pos;
                while (eol < body_off && g_hdrbuf[eol] != '\n') eol++;
                int line_len = eol - pos;
                if (line_len > 0 && g_hdrbuf[pos + line_len - 1] == '\r')
                    line_len--;
                if (!first && line_len > 0) {
                    static char line[1200];
                    int copy = line_len < (int)sizeof(line) - 1
                                   ? line_len
                                   : (int)sizeof(line) - 1;
                    memcpy(line, g_hdrbuf + pos, (size_t)copy);
                    line[copy] = 0;
                    int colon = -1;
                    for (int i = 0; line[i]; i++)
                        if (line[i] == ':') { colon = i; break; }
                    if (colon > 0) {
                        line[colon] = 0;
                        const char *value = line + colon + 1;
                        while (*value == ' ' || *value == '\t') value++;
                        if (seq_ci(line, "content-length")) {
                            long long v = 0;
                            bool any = false, bad = false;
                            for (const char *p = value; *p; p++) {
                                if (*p < '0' || *p > '9') { bad = true; break; }
                                v = v * 10 + (*p - '0');
                                if (v > (1ll << 40)) { bad = true; break; }
                                any = true;
                            }
                            if (any && !bad) content_length = v;
                        } else if (seq_ci(line, "transfer-encoding")) {
                            if (contains_ci(value, "chunked")) chunked = true;
                        } else if (seq_ci(line, "location")) {
                            int i = 0;
                            while (value[i] &&
                                   i < (int)sizeof(location) - 1) {
                                location[i] = value[i];
                                i++;
                            }
                            location[i] = 0;
                        }
                    }
                }
                first = false;
                pos = eol + 1;
            }
        }
        if (status == 301 || status == 302 || status == 303 ||
            status == 307 || status == 308) {
            if (location[0] == 0) {
                set_err_code(ctx, "redirect sem Location, HTTP", status);
                goto done;
            }
            if (!resolve_redirect(ctx, url, location, redirect_url,
                                  redirect_cap))
                goto done;
            *is_redirect = true;
            ok = true;
            goto done;
        }
        if (status != 200) {
            TextBuf t;
            if (ctx.err && ctx.errcap > 0) {
                t.init(ctx.err, ctx.errcap);
                t.add("HTTP ");
                t.add_int(status);
                t.add(" de ");
                t.add(url.host);
            }
            goto done;
        }
        BodySrc src;
        src.conn = &conn;
        src.stash_pos = body_off;
        src.stash_len = hdr_len;
        src.eof = false;
        ok = stream_body(ctx, src, sink, chunked, content_length);
    }
done:
    plat_close(conn.sock);
    return ok;
}

volatile int g_busy = 0;

} // namespace

// Fonte de entropia do BearSSL (substitui rand/sysrng.c, nao vendorizado:
// no Xbox ele tentaria /dev/urandom por causa dos macros __linux__ do
// xenon-gcc). Chamado pelo motor TLS a cada conexao nova.
extern "C" {
static int upd_seeder(const br_prng_class **ctx) {
    unsigned char tmp[64];
    if (!fill_random(tmp, (int)sizeof(tmp))) return 0;
    (*ctx)->update(ctx, tmp, sizeof(tmp));
    return 1;
}
br_prng_seeder br_prng_seeder_system(const char **name) {
    if (name) *name =
#ifdef UPD_POSIX
        "getrandom";
#else
        "XeCryptRandom";
#endif
    return &upd_seeder;
}
} // extern "C"

bool upd_https_get(const char *url, UpdSink &sink, volatile int *cancel,
                   volatile long long *progress, char *err, int errcap,
                   int timeout_ms) {
    Ctx ctx;
    ctx.cancel = cancel;
    ctx.progress = progress;
    ctx.err = err;
    ctx.errcap = errcap;
    ctx.delivered = 0;
    ctx.host = "";
    if (err && errcap > 0) err[0] = 0;
    if (progress) *progress = 0;
    if (!url || !url[0]) {
        set_err(ctx, "URL vazia");
        return false;
    }
    if (g_busy) {
        set_err(ctx, "ja ha um download em andamento");
        return false;
    }
    g_busy = 1;
    if (timeout_ms <= 0) timeout_ms = 120000;
    ctx.deadline_ms = now_ms() + (uint64_t)timeout_ms;

    static char cur_url[1400];
    static char next_url[1400];
    bool ok = false;
    if (slen(url) >= (int)sizeof(cur_url)) {
        set_err(ctx, "URL longa demais");
        goto out;
    }
    memcpy(cur_url, url, (size_t)slen(url) + 1);
    for (int hop = 0;; hop++) {
        static Url parsed; // estatico: pilha da thread do kernel e pequena
        if (!parse_url(ctx, cur_url, parsed)) break;
        bool is_redirect = false;
        if (!http_get_once(ctx, parsed, sink, next_url,
                           (int)sizeof(next_url), &is_redirect))
            break;
        if (!is_redirect) {
            ok = true;
            break;
        }
        if (hop >= 5) {
            set_err(ctx, "redirects demais (mais de 5)");
            break;
        }
        memcpy(cur_url, next_url, (size_t)slen(next_url) + 1);
    }
out:
    g_busy = 0;
    return ok;
}

// v1.1.2: autoteste TLS sem rede (menu AUTOTESTE TLS). Vetores
// conhecidos: SHA-256("abc"), hash estilo ServerKeyExchange
// (client_random||server_random||params) via multihash e verificacao
// ECDSA P-256/SHA-256 ASN.1 dessa assinatura (gerada com openssl).
// Isola cripto de rede: se aqui der OK e a procura falhar, o problema
// esta no transporte/handshake, nao na primitiva.
bool upd_selftest(char *out, int cap) {
    static const unsigned char pub[65] = {
        0x04,0x34,0xbb,0xb0,0x12,0x98,0x7c,0x0b,0x91,0x91,0x13,0x91,
        0xb8,0x06,0xa7,0x29,0xe6,0xbe,0x5f,0xd1,0xf3,0xaf,0xb5,0xa3,
        0x83,0x13,0xab,0x79,0x26,0x59,0x72,0x84,0x17,0x38,0x35,0xa5,
        0xbe,0x6c,0x39,0xf4,0x4d,0xea,0xf6,0x33,0xad,0x6a,0xa2,0x27,
        0x8d,0xb3,0x03,0xe2,0x1f,0x20,0x33,0x67,0xdc,0x70,0x4b,0x3b,
        0x4e,0x42,0x8b,0x5f,0xa6};
    static const unsigned char sig[70] = {
        0x30,0x44,0x02,0x20,0x22,0x52,0x20,0x20,0x42,0x32,0x97,0x1a,
        0x57,0xe7,0xa9,0x9d,0x07,0x60,0x84,0xcc,0xb1,0xf2,0xc0,0xf0,
        0xe3,0xda,0x57,0xc2,0xdf,0x82,0x99,0xca,0xfe,0xae,0xf9,0x68,
        0x02,0x20,0x39,0xbd,0xd7,0x7b,0x05,0xc2,0x15,0xa8,0x26,0x52,
        0x1c,0x8f,0xad,0xbb,0x60,0x4f,0x65,0x83,0xa4,0xdc,0xd3,0x6d,
        0x48,0x11,0xc6,0x3c,0x57,0x9d,0x33,0xea,0xed,0x11};
    static const unsigned char sha_abc[32] = {
        0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,
        0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,
        0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    static const unsigned char ske_hash[32] = {
        0x1e,0x80,0x61,0x44,0xc7,0xd5,0x03,0x7b,0x10,0x0b,0xdb,0x90,
        0xd7,0xd9,0x3b,0x65,0xe3,0xab,0x8c,0xae,0xa1,0x22,0xa9,0x5a,
        0x8e,0x28,0x4c,0xe6,0xaa,0x18,0x3b,0x64};
    unsigned char hv[32];
    br_sha256_context sc;
    br_sha256_init(&sc);
    br_sha256_update(&sc, "abc", 3);
    br_sha256_out(&sc, hv);
    bool sha_ok = memcmp(hv, sha_abc, 32) == 0;
    // Hash estilo SKE via multihash, como no verify_SKE_sig.
    unsigned char cr[32], sr[32], point[65], head[4];
    for (int i = 0; i < 32; i++) { cr[i] = 0x11; sr[i] = 0x22; }
    point[0] = 0x04;
    for (int i = 1; i < 65; i++) point[i] = 0x33;
    head[0] = 3; head[1] = 0; head[2] = BR_EC_secp256r1; head[3] = 65;
    br_multihash_context mhc;
    br_multihash_zero(&mhc);
    br_multihash_context eng_mh;
    br_multihash_zero(&eng_mh);
    br_multihash_setimpl(&eng_mh, br_sha256_ID, &br_sha256_vtable);
    memcpy((void *)mhc.impl, eng_mh.impl, sizeof eng_mh.impl); // = copyimpl do verify_SKE_sig
    br_multihash_init(&mhc);
    br_multihash_update(&mhc, cr, sizeof cr);
    br_multihash_update(&mhc, sr, sizeof sr);
    br_multihash_update(&mhc, head, sizeof head);
    br_multihash_update(&mhc, point, sizeof point);
    size_t hv_len = br_multihash_out(&mhc, br_sha256_ID, hv);
    bool mh_ok = hv_len == 32 && memcmp(hv, ske_hash, 32) == 0;
    br_ec_public_key pk;
    pk.curve = BR_EC_secp256r1;
    pk.q = (unsigned char *)pub;
    pk.qlen = sizeof pub;
    bool ec_ok = br_ecdsa_i15_vrfy_asn1(&br_ec_p256_m15, hv, hv_len,
                                         &pk, sig, sizeof sig) != 0;
    static const unsigned char pub2[65] = {0x04,0x11,0xa3,0x17,0xda,0xc4,0xe0,0xf4,0xf5,0x20,0xf8,0x4d,0x7a,0xff,0xae,0xd6,0x1a,0x87,0xa6,0x32,0x52,0x47,0x5d,0x63,0x7a,0x03,0xd2,0xfb,0x8c,0x77,0xe1,0xe8,0x58,0x56,0xdd,0x3f,0x30,0x5e,0xb5,0x4b,0x77,0x46,0xc6,0xb0,0x33,0x8d,0x17,0xab,0x24,0x6b,0xf9,0xcd,0x75,0x92,0x07,0x26,0xf5,0xa0,0x54,0xb5,0x17,0x2d,0x1c,0x3a,0xb9};
    static const unsigned char hv71[32] = {0x53,0x5d,0x65,0x48,0x71,0x20,0x39,0x82,0x50,0xdb,0x66,0x62,0xb8,0x0c,0xa8,0x39,0x20,0x77,0xb5,0x64,0x67,0x75,0xe6,0x1a,0xb8,0xdb,0xdc,0x46,0x44,0xd0,0x45,0x6e};
    static const unsigned char sig71[71] = {0x30,0x45,0x02,0x21,0x00,0xa4,0x6d,0x86,0x70,0x41,0xb7,0xd8,0x46,0x30,0xe0,0xca,0xd5,0x43,0x72,0x85,0x03,0x7d,0xd0,0x82,0x70,0x9a,0x07,0x78,0x05,0xa7,0x5a,0x79,0x80,0x5a,0x9c,0x66,0xc4,0x02,0x20,0x79,0x93,0x73,0xee,0x7b,0x7c,0x29,0xec,0x14,0x4f,0xcd,0xae,0x54,0xa9,0xc6,0x8d,0x18,0x54,0xd9,0xfd,0x90,0xa8,0xfe,0xd9,0xa2,0xa3,0x80,0xec,0x23,0xb6,0xfe,0x1d};
    static const unsigned char hv72[32] = {0x6a,0x06,0xa2,0xb6,0x78,0xc3,0x55,0x6e,0x97,0x09,0xc2,0x8f,0x18,0xd9,0x8b,0xb3,0x28,0x89,0x10,0x4e,0xd7,0xbe,0xf3,0x66,0x10,0xa2,0x49,0x78,0xf4,0x75,0xbf,0x12};
    static const unsigned char sig72[72] = {0x30,0x46,0x02,0x21,0x00,0x8c,0x00,0xd2,0xe6,0xd0,0x5f,0xf4,0xff,0x91,0xb0,0x89,0xf0,0xd9,0x4a,0xa0,0xc3,0xb9,0x9a,0xba,0x3d,0xe3,0x0f,0xae,0xb0,0x65,0x15,0xb6,0x1a,0xa4,0x02,0x87,0xca,0x02,0x21,0x00,0xf4,0x3b,0xb7,0x7e,0xd9,0x92,0xa5,0xe6,0x84,0x20,0xf1,0x64,0x87,0xa8,0x6a,0x06,0x14,0x50,0x4b,0x97,0x71,0xaa,0x47,0x69,0xd2,0x60,0x74,0x88,0x53,0x5b,0xa4,0x6e};
    // v1.1.5 vetores extras: r/s 32+33 (SIG71B) e 31+32
    static const unsigned char pub3[65] = {0x04,0x44,0x2d,0x4a,0x05,0xc6,0x03,0xe6,0xce,0xa5,0x02,0x87,0x0b,0x6e,0x79,0xa4,0x87,0x01,0xdd,0x74,0x0c,0xb2,0xa7,0xa5,0x5c,0xd4,0x97,0x00,0xc9,0xf8,0x24,0x7d,0xfe,0x3f,0xf2,0xa1,0xcd,0x64,0xc3,0x1b,0xd3,0x9f,0x7c,0x93,0x76,0x53,0xcc,0x2a,0x72,0xa5,0x88,0x72,0x7a,0x19,0x88,0xb1,0x5c,0x3e,0xc6,0xfe,0x0b,0x35,0x2f,0x06,0xe9};
    static const unsigned char hv71b[32] = {0xa8,0xb2,0x75,0xf5,0x54,0x29,0x52,0x97,0xbb,0x9c,0x16,0xf2,0xe2,0x70,0x03,0xca,0xfa,0x7e,0xe7,0x86,0x09,0x2c,0x64,0xb3,0xd9,0xde,0x11,0x17,0x2c,0xae,0x2b,0x22};
    static const unsigned char sig71b[71] = {0x30,0x45,0x02,0x20,0x4d,0x17,0x67,0xe1,0xb3,0xc2,0x77,0x20,0x2e,0x62,0xb3,0xfc,0x8b,0x42,0xc2,0xde,0xc9,0x11,0x9c,0x8c,0x08,0x66,0x89,0xab,0x0c,0xaa,0x1e,0xf3,0x46,0xef,0xe4,0x8e,0x02,0x21,0x00,0xc1,0x7f,0x44,0xf8,0x7f,0xe0,0xad,0x27,0xc0,0xc5,0x09,0x5f,0xcf,0xa5,0x4e,0xd3,0x3c,0x86,0xbe,0xc2,0xa8,0xeb,0x51,0x15,0xe5,0x7c,0x46,0x4a,0x53,0x35,0xa0,0xef};
    static const unsigned char hv69[32] = {0x95,0xea,0x0a,0x0e,0xa6,0x6a,0x5c,0xdd,0x41,0x6a,0x50,0xef,0x59,0x26,0x53,0x53,0x0d,0xe7,0x5c,0xf5,0xf3,0x6b,0xe2,0xc3,0xaf,0xf3,0x12,0xb6,0xfc,0x2c,0xba,0xad};
    static const unsigned char sig69[69] = {0x30,0x43,0x02,0x1f,0x78,0x32,0xae,0x77,0x01,0x88,0x1b,0xab,0xaf,0x55,0x3b,0x5a,0xfc,0xc9,0xf9,0x39,0x60,0xbb,0x1e,0xcc,0x6d,0xf1,0xed,0x52,0x76,0x74,0xd8,0x49,0xd8,0x86,0x36,0x02,0x20,0x30,0xf3,0xfb,0x97,0x63,0xc8,0xae,0x6b,0xc9,0x2d,0x47,0x6a,0xf7,0xae,0xaa,0xa0,0x3e,0xa1,0x13,0xf8,0x3b,0xa4,0xee,0x0c,0xd7,0x01,0x89,0x20,0x15,0x63,0x5d,0x7c};
    br_ec_public_key pk2;
    pk2.curve = BR_EC_secp256r1;
    pk2.q = (unsigned char *)pub2;
    pk2.qlen = sizeof pub2;
    bool ec71_ok = br_ecdsa_i15_vrfy_asn1(&br_ec_p256_m15, hv71, 32,
                                          &pk2, sig71, sizeof sig71) != 0;
    bool ec72_ok = br_ecdsa_i15_vrfy_asn1(&br_ec_p256_m15, hv72, 32,
                                          &pk2, sig72, sizeof sig72) != 0;
    br_ec_public_key pk3;
    pk3.curve = BR_EC_secp256r1;
    pk3.q = (unsigned char *)pub3;
    pk3.qlen = sizeof pub3;
    bool ec71b_ok = br_ecdsa_i15_vrfy_asn1(&br_ec_p256_m15, hv71b, 32,
                                           &pk3, sig71b,
                                           sizeof sig71b) != 0;
    bool ec69_ok = br_ecdsa_i15_vrfy_asn1(&br_ec_p256_m15, hv69, 32,
                                          &pk3, sig69,
                                          sizeof sig69) != 0;
    TextBuf t;
    t.init(out, cap);
    t.add("SHA256 "); t.add(sha_ok ? "OK" : "FALHOU");
    t.add(" / HASH-SKE "); t.add(mh_ok ? "OK" : "FALHOU");
    t.add(" / ECDSA-P256 "); t.add(ec_ok ? "OK" : "FALHOU");
    t.add(" / SIG71 "); t.add(ec71_ok ? "OK" : "FALHOU");
    t.add(" / SIG72 "); t.add(ec72_ok ? "OK" : "FALHOU");
    t.add(" / SIG71B "); t.add(ec71b_ok ? "OK" : "FALHOU");
    t.add(" / SIG69 "); t.add(ec69_ok ? "OK" : "FALHOU");
    if (g_tls_info[0]) { t.add(" / ULTIMO: "); t.add(g_tls_info); }
    return sha_ok && mh_ok && ec_ok && ec71_ok && ec72_ok &&
           ec71b_ok && ec69_ok;
}
