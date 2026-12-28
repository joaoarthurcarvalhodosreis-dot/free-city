// Cidade Livre online (v2.3) -- pure helpers, header-only, endian-safe.
//
// Everything here is byte-level protocol logic with no socket calls, so
// the host test can drive it with canned packets:
//   - IPv4 text parse + private/CGNAT classification
//   - on-screen IP+room-code entry model (D-pad / touch keypad)
//   - DNS A-query build/parse (Xbox has no gethostbyname in this SDK,
//     so STUN hostnames are resolved by hand over UDP)
//   - STUN binding request build / response parse (XOR-MAPPED-ADDRESS)
//   - UPnP IGD: SSDP M-SEARCH, LOCATION + URL parse, device description
//     controlURL/serviceType extraction, SOAP Add/DeletePortMapping
//     request building and response (success / fault errorCode) parsing
//
// IPs are uint32 in host order: (a<<24)|(b<<16)|(c<<8)|d, as in lan_net.h.
#ifndef ONLINE_H
#define ONLINE_H

#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>

// ------------------------------------------------------------ IPv4 basics
static inline bool onl_parse_ip(const char *s, uint32_t &ip) {
    if (!s) return false;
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

// Private / loopback / link-local / CGNAT (100.64/10): an address in one
// of these ranges as the "public" IP means the player is behind carrier
// NAT or double NAT and direct hosting will not work without help.
static inline bool onl_ip_is_private(uint32_t ip) {
    uint32_t a = ip >> 24, b = (ip >> 16) & 255;
    if (a == 10 || a == 127 || a == 0) return true;
    if (a == 172 && b >= 16 && b <= 31) return true;
    if (a == 192 && b == 168) return true;
    if (a == 169 && b == 254) return true;      // link-local
    if (a == 100 && b >= 64 && b <= 127) return true; // CGNAT shared space
    if (a >= 224) return true;                  // multicast / reserved
    return false;
}
static inline bool onl_ip_is_cgnat(uint32_t ip) {
    return (ip >> 24) == 100 && ((ip >> 16) & 255) >= 64 &&
           ((ip >> 16) & 255) <= 127;
}

// ------------------------------------------------------- IP entry (UI model)
// 21 digit slots: 4 octets x 3 digits + 5-digit port + 4-digit room
// code. Port 00000 means "default" (27960 direct / 27961 relay), so the
// common case stays IP+code only. Cursor 0..20. D-pad up/down edits the
// digit, left/right moves; touch keypad sets the digit and advances.
struct OnlIpEntry {
    uint8_t digit[21];
    int cursor;
    void init(uint32_t ip, int code) { init(ip, 0, code); }
    void init(uint32_t ip, int port, int code) {
        for (int i = 0; i < 4; i++) {
            int v = (int)((ip >> (24 - 8 * i)) & 255);
            digit[i * 3 + 0] = (uint8_t)(v / 100);
            digit[i * 3 + 1] = (uint8_t)((v / 10) % 10);
            digit[i * 3 + 2] = (uint8_t)(v % 10);
        }
        if (port < 0) port = 0;
        if (port > 99999) port = 99999;
        for (int i = 4; i >= 0; i--) {
            digit[12 + i] = (uint8_t)(port % 10);
            port /= 10;
        }
        if (code < 0) code = 0;
        if (code > 9999) code = 9999;
        digit[17] = (uint8_t)(code / 1000);
        digit[18] = (uint8_t)((code / 100) % 10);
        digit[19] = (uint8_t)((code / 10) % 10);
        digit[20] = (uint8_t)(code % 10);
        cursor = 0;
    }
    int octet(int i) const {
        return digit[i * 3] * 100 + digit[i * 3 + 1] * 10 + digit[i * 3 + 2];
    }
    int port() const {
        int v = 0;
        for (int i = 0; i < 5; i++) v = v * 10 + digit[12 + i];
        return v;
    }
    bool valid() const {
        for (int i = 0; i < 4; i++) if (octet(i) > 255) return false;
        if (port() > 65535) return false;
        uint32_t ip = to_ip();
        return ip != 0 && ip != 0xFFFFFFFFu;
    }
    uint32_t to_ip() const {
        uint32_t ip = 0;
        for (int i = 0; i < 4; i++) {
            int v = octet(i);
            if (v > 255) v = 255;
            ip = (ip << 8) | (uint32_t)v;
        }
        return ip;
    }
    int code() const {
        return digit[17] * 1000 + digit[18] * 100 + digit[19] * 10 + digit[20];
    }
    void move(int d) {
        cursor += d;
        if (cursor < 0) cursor = 0;
        if (cursor > 20) cursor = 20;
    }
    void bump(int d) { // up/down on the digit under the cursor
        int v = (digit[cursor] + d) % 10;
        if (v < 0) v += 10;
        digit[cursor] = (uint8_t)v;
    }
    void set_digit_advance(int d) { // touch keypad
        if (d < 0 || d > 9) return;
        digit[cursor] = (uint8_t)d;
        if (cursor < 20) cursor++;
    }
    void backspace() { // touch keypad erase: zero current, else step back
        if (digit[cursor] != 0) digit[cursor] = 0;
        else if (cursor > 0) digit[--cursor] = 0;
    }
    // "192.168.000.010:27960 COD 1234", [ ] around the cursor digit.
    void format(char *buf, int cap) const {
        int n = 0;
        for (int i = 0; i < 21 && n < cap - 8; i++) {
            if (i == 12) n += snprintf(buf + n, (size_t)(cap - n), ":");
            else if (i == 17) n += snprintf(buf + n, (size_t)(cap - n), " COD ");
            else if (i > 0 && i < 12 && i % 3 == 0)
                n += snprintf(buf + n, (size_t)(cap - n), ".");
            if (i == cursor)
                n += snprintf(buf + n, (size_t)(cap - n), "[%u]", digit[i]);
            else
                n += snprintf(buf + n, (size_t)(cap - n), "%u", digit[i]);
        }
        if (cap > 0) buf[cap - 1] = 0;
    }
};

// ------------------------------------------------------------------- DNS
// Minimal A-record query/response (RFC 1035), enough to resolve the STUN
// hostname on the Xbox, whose SDK header has no resolver entry point.
static inline int onl_dns_build_query(uint8_t *buf, int cap, uint16_t id,
                                      const char *name) {
    if (!buf || !name || cap < 32) return 0;
    memset(buf, 0, 12);
    buf[0] = (uint8_t)(id >> 8); buf[1] = (uint8_t)id;
    buf[2] = 0x01; // RD
    buf[5] = 1;    // QDCOUNT
    int n = 12;
    const char *p = name;
    while (*p) {
        const char *dot = strchr(p, '.');
        int len = dot ? (int)(dot - p) : (int)strlen(p);
        if (len <= 0 || len > 63 || n + len + 6 > cap) return 0;
        buf[n++] = (uint8_t)len;
        memcpy(buf + n, p, (size_t)len);
        n += len;
        p += len + (dot ? 1 : 0);
    }
    buf[n++] = 0;
    buf[n++] = 0; buf[n++] = 1; // QTYPE A
    buf[n++] = 0; buf[n++] = 1; // QCLASS IN
    return n;
}

// Skips a (possibly compressed) DNS name at off; returns offset after it
// or -1 when malformed. Compression pointers end the name in place.
static inline int onl_dns_skip_name(const uint8_t *buf, int len, int off) {
    int jumps = 0;
    while (off < len) {
        uint8_t l = buf[off];
        if (l == 0) return off + 1;
        if ((l & 0xC0) == 0xC0) {
            if (off + 1 >= len) return -1;
            if (++jumps > 8) return -1; // pointer loop guard (we stop here)
            return off + 2;
        }
        if (l > 63 || off + 1 + l > len) return -1;
        off += 1 + l;
    }
    return -1;
}

static inline bool onl_dns_parse_a(const uint8_t *buf, int len, uint16_t id,
                                   uint32_t &ip_out) {
    if (!buf || len < 12) return false;
    if (buf[0] != (uint8_t)(id >> 8) || buf[1] != (uint8_t)id) return false;
    if (!(buf[2] & 0x80)) return false;          // not a response
    if ((buf[3] & 0x0F) != 0) return false;      // RCODE != NOERROR
    int qd = (buf[4] << 8) | buf[5];
    int an = (buf[6] << 8) | buf[7];
    int off = 12;
    for (int i = 0; i < qd; i++) {
        off = onl_dns_skip_name(buf, len, off);
        if (off < 0 || off + 4 > len) return false;
        off += 4;
    }
    for (int i = 0; i < an; i++) {
        off = onl_dns_skip_name(buf, len, off);
        if (off < 0 || off + 10 > len) return false;
        int type = (buf[off] << 8) | buf[off + 1];
        int rdlen = (buf[off + 8] << 8) | buf[off + 9];
        off += 10;
        if (off + rdlen > len) return false;
        if (type == 1 && rdlen == 4) {
            ip_out = ((uint32_t)buf[off] << 24) | ((uint32_t)buf[off + 1] << 16) |
                     ((uint32_t)buf[off + 2] << 8) | (uint32_t)buf[off + 3];
            return ip_out != 0;
        }
        off += rdlen;
    }
    return false;
}

// ------------------------------------------------------------------ STUN
// RFC 5389 binding request/response. The request goes out on the game
// socket itself, so the mapped address is the NAT mapping of UDP 27960.
static const uint32_t ONL_STUN_COOKIE = 0x2112A442u;

static inline int onl_stun_build_request(uint8_t *buf, int cap,
                                         const uint8_t txn[12]) {
    if (!buf || cap < 20) return 0;
    memset(buf, 0, 20);
    buf[1] = 0x01; // binding request 0x0001
    buf[4] = 0x21; buf[5] = 0x12; buf[6] = 0xA4; buf[7] = 0x42;
    memcpy(buf + 8, txn, 12);
    return 20;
}

static inline bool onl_stun_parse_response(const uint8_t *buf, int len,
                                           const uint8_t txn[12],
                                           uint32_t &ip_out,
                                           uint16_t &port_out) {
    if (!buf || len < 20) return false;
    if (buf[0] != 0x01 || buf[1] != 0x01) return false; // binding success
    int msg_len = (buf[2] << 8) | buf[3];
    if (20 + msg_len > len) return false;
    if (memcmp(buf + 4, "\x21\x12\xA4\x42", 4) != 0) return false;
    if (txn && memcmp(buf + 8, txn, 12) != 0) return false;
    bool have_xor = false, have_plain = false;
    uint32_t xor_ip = 0, plain_ip = 0;
    uint16_t xor_port = 0, plain_port = 0;
    int off = 20, end = 20 + msg_len;
    while (off + 4 <= end) {
        int type = (buf[off] << 8) | buf[off + 1];
        int alen = (buf[off + 2] << 8) | buf[off + 3];
        off += 4;
        if (off + alen > end) return false;
        if ((type == 0x0020 || type == 0x0001) && alen >= 8 &&
            buf[off + 1] == 0x01) { // IPv4 family
            uint16_t port = (uint16_t)((buf[off + 2] << 8) | buf[off + 3]);
            uint32_t ip = ((uint32_t)buf[off + 4] << 24) |
                          ((uint32_t)buf[off + 5] << 16) |
                          ((uint32_t)buf[off + 6] << 8) | (uint32_t)buf[off + 7];
            if (type == 0x0020) {
                have_xor = true;
                xor_ip = ip ^ ONL_STUN_COOKIE;
                xor_port = (uint16_t)(port ^ 0x2112);
            } else {
                have_plain = true;
                plain_ip = ip;
                plain_port = port;
            }
        }
        off += (alen + 3) & ~3; // attributes are 4-byte aligned
    }
    if (have_xor) { ip_out = xor_ip; port_out = xor_port; return ip_out != 0; }
    if (have_plain) { ip_out = plain_ip; port_out = plain_port; return ip_out != 0; }
    return false;
}

// ------------------------------------------------------------------ UPnP
// v3.2: search targets cycled on retries. Some routers only answer
// one of these (or only answer unicast SSDP, see gateway candidates).
static const char *const ONL_SSDP_TARGETS[5] = {
    "urn:schemas-upnp-org:device:InternetGatewayDevice:1",
    "urn:schemas-upnp-org:device:InternetGatewayDevice:2",
    "urn:schemas-upnp-org:service:WANIPConnection:1",
    "urn:schemas-upnp-org:service:WANPPPConnection:1",
    "upnp:rootdevice"
};
static inline int onl_ssdp_build_search_st(char *buf, int cap,
                                           const char *st,
                                           const char *host_hdr) {
    if (!buf || !st || cap < 256) return 0;
    int n = snprintf(buf, (size_t)cap,
        "M-SEARCH * HTTP/1.1\r\n"
        "HOST: %s\r\n"
        "MAN: \"ssdp:discover\"\r\n"
        "MX: 2\r\n"
        "ST: %s\r\n"
        "\r\n",
        host_hdr ? host_hdr : "239.255.255.250:1900", st);
    return n > 0 && n < cap ? n : 0;
}
static inline int onl_ssdp_build_search(char *buf, int cap) {
    return onl_ssdp_build_search_st(buf, cap, ONL_SSDP_TARGETS[0], NULL);
}

// Likely gateway addresses for a /24-ish home LAN: .1 and .254 of the
// local subnet (plus 192.168.0.1 / 192.168.1.1 when they differ).
// Returns how many were written to out[] (deduped, never the local IP).
static inline int onl_gateway_candidates(uint32_t local_ip, uint32_t *out,
                                         int cap) {
    if (!out || cap <= 0 || local_ip == 0) return 0;
    uint32_t base = local_ip & 0xFFFFFF00u;
    uint32_t cand[4] = {base | 1u, base | 254u, 0xC0A80001u, 0xC0A80101u};
    int n = 0;
    for (int i = 0; i < 4 && n < cap; i++) {
        if (cand[i] == local_ip || cand[i] == 0) continue;
        bool dup = false;
        for (int j = 0; j < n; j++) if (out[j] == cand[i]) dup = true;
        if (!dup) out[n++] = cand[i];
    }
    return n;
}

// Case-insensitive substring search (ASCII), NULL when absent.
static inline const char *onl_strcasestr(const char *hay, const char *needle) {
    if (!hay || !needle || !*needle) return NULL;
    size_t nl = strlen(needle);
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nl && p[i]) {
            char a = p[i], b = needle[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
            if (a != b) break;
            i++;
        }
        if (i == nl) return p;
    }
    return NULL;
}

// Extracts the LOCATION URL from an SSDP response into out.
static inline bool onl_ssdp_parse_location(const char *resp, int len,
                                           char *out, int cap) {
    if (!resp || len <= 0 || !out || cap < 16) return false;
    // work on a bounded NUL-terminated copy
    char tmp[1024];
    int n = len < (int)sizeof(tmp) - 1 ? len : (int)sizeof(tmp) - 1;
    memcpy(tmp, resp, (size_t)n);
    tmp[n] = 0;
    const char *p = onl_strcasestr(tmp, "location:");
    if (!p) return false;
    p += 9;
    while (*p == ' ' || *p == '\t') p++;
    int i = 0;
    while (p[i] && p[i] != '\r' && p[i] != '\n' && p[i] != ' ' &&
           i < cap - 1) {
        out[i] = p[i];
        i++;
    }
    out[i] = 0;
    return i > 7; // at least "http://x"
}

// Splits http://host[:port]/path into ip (host must be IPv4), port, path.
static inline bool onl_parse_http_url(const char *url, uint32_t &ip,
                                      uint16_t &port, char *path, int cap) {
    if (!url || !path || cap < 2) return false;
    const char *p = url;
    if (strncmp(p, "http://", 7) != 0) return false;
    p += 7;
    char host[64];
    int hi = 0;
    while (*p && *p != ':' && *p != '/' && hi < (int)sizeof(host) - 1)
        host[hi++] = *p++;
    host[hi] = 0;
    if (!onl_parse_ip(host, ip)) return false;
    port = 80;
    if (*p == ':') {
        p++;
        int v = 0;
        if (*p < '0' || *p > '9') return false;
        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            if (v > 65535) return false;
            p++;
        }
        port = (uint16_t)v;
    }
    if (*p == 0) {
        if (cap < 2) return false;
        path[0] = '/'; path[1] = 0;
        return true;
    }
    if (*p != '/') return false;
    int i = 0;
    while (p[i] && i < cap - 1) { path[i] = p[i]; i++; }
    path[i] = 0;
    return true;
}

// Finds the WANIPConnection/WANPPPConnection controlURL in a device
// description XML. service_out gets the full serviceType URN found.
static inline bool onl_upnp_parse_control(const char *xml,
                                          char *control, int control_cap,
                                          char *service, int service_cap) {
    if (!xml || !control || control_cap < 2) return false;
    static const char *TYPES[2] = {
        "urn:schemas-upnp-org:service:WANIPConnection:",
        "urn:schemas-upnp-org:service:WANPPPConnection:"
    };
    for (int t = 0; t < 2; t++) {
        const char *svc = strstr(xml, TYPES[t]);
        if (!svc) continue;
        // full URN including version digit(s)
        if (service && service_cap > 2) {
            int i = 0;
            while (svc[i] && svc[i] != '<' && svc[i] != '"' &&
                   i < service_cap - 1) {
                service[i] = svc[i];
                i++;
            }
            service[i] = 0;
        }
        // controlURL of the same <service> block: search forward from the
        // serviceType, but not past the next </service>.
        const char *end = strstr(svc, "</service>");
        const char *cu = onl_strcasestr(svc, "<controlURL>");
        if (!cu || (end && cu > end)) continue;
        cu += 12;
        const char *close = strchr(cu, '<');
        if (!close) continue;
        int i = 0;
        while (cu + i < close && i < control_cap - 1) {
            control[i] = cu[i];
            i++;
        }
        control[i] = 0;
        if (i > 0) return true;
    }
    return false;
}

// SOAP request for AddPortMapping (add=true) / DeletePortMapping.
// internal_ip is dotted text; lease seconds (0 = permanent on Add).
static inline int onl_upnp_build_soap(char *buf, int cap, bool add,
                                      const char *host_hdr,
                                      const char *control_path,
                                      const char *service_type,
                                      uint16_t ext_port,
                                      const char *internal_ip,
                                      uint16_t int_port, int lease_s) {
    if (!buf || !host_hdr || !control_path || !service_type ||
        !internal_ip || cap < 512)
        return 0;
    char body[768];
    int bl;
    if (add) {
        bl = snprintf(body, sizeof(body),
            "<?xml version=\"1.0\"?>"
            "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
            "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
            "<s:Body><u:AddPortMapping xmlns:u=\"%s\">"
            "<NewRemoteHost></NewRemoteHost>"
            "<NewExternalPort>%u</NewExternalPort>"
            "<NewProtocol>UDP</NewProtocol>"
            "<NewInternalPort>%u</NewInternalPort>"
            "<NewInternalClient>%s</NewInternalClient>"
            "<NewEnabled>1</NewEnabled>"
            "<NewPortMappingDescription>Cidade Livre</NewPortMappingDescription>"
            "<NewLeaseDuration>%d</NewLeaseDuration>"
            "</u:AddPortMapping></s:Body></s:Envelope>",
            service_type, (unsigned)ext_port, (unsigned)int_port,
            internal_ip, lease_s);
    } else {
        bl = snprintf(body, sizeof(body),
            "<?xml version=\"1.0\"?>"
            "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
            "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
            "<s:Body><u:DeletePortMapping xmlns:u=\"%s\">"
            "<NewRemoteHost></NewRemoteHost>"
            "<NewExternalPort>%u</NewExternalPort>"
            "<NewProtocol>UDP</NewProtocol>"
            "</u:DeletePortMapping></s:Body></s:Envelope>",
            service_type, (unsigned)ext_port);
    }
    if (bl <= 0 || bl >= (int)sizeof(body)) return 0;
    int n = snprintf(buf, (size_t)cap,
        "POST %s HTTP/1.1\r\n"
        "HOST: %s\r\n"
        "CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n"
        "SOAPACTION: \"%s#%s\"\r\n"
        "CONTENT-LENGTH: %d\r\n"
        "CONNECTION: close\r\n"
        "\r\n%s",
        control_path, host_hdr, service_type,
        add ? "AddPortMapping" : "DeletePortMapping", bl, body);
    return n > 0 && n < cap ? n : 0;
}

// HTTP GET for the device description.
static inline int onl_http_build_get(char *buf, int cap, const char *host_hdr,
                                     const char *path) {
    if (!buf || !host_hdr || !path || cap < 128) return 0;
    int n = snprintf(buf, (size_t)cap,
        "GET %s HTTP/1.1\r\nHOST: %s\r\nCONNECTION: close\r\n\r\n",
        path, host_hdr);
    return n > 0 && n < cap ? n : 0;
}

// SOAP result: 1 = success (200 + action response), 0 = fault
// (error_code filled when present), -1 = unrecognized/incomplete.
static inline int onl_upnp_parse_soap_result(const char *resp, int len,
                                             bool add, int &error_code) {
    error_code = 0;
    if (!resp || len <= 0) return -1;
    char tmp[2048];
    int n = len < (int)sizeof(tmp) - 1 ? len : (int)sizeof(tmp) - 1;
    memcpy(tmp, resp, (size_t)n);
    tmp[n] = 0;
    const char *ec = onl_strcasestr(tmp, "<errorCode>");
    if (ec) {
        error_code = atoi(ec + 11);
        return 0;
    }
    if (strstr(tmp, add ? "AddPortMappingResponse"
                        : "DeletePortMappingResponse"))
        return 1;
    if (onl_strcasestr(tmp, "fault")) return 0;
    return -1;
}


// ------------------------------------------------- NAT-PMP + PCP (v3.2)
// Fallbacks when UPnP SSDP gets no answer (Arthur's router): many
// gateways speak NAT-PMP (UDP 5351) or PCP even with UPnP off.
static inline int onl_natpmp_build_map(uint8_t *buf, int cap,
                                       uint16_t internal_port,
                                       uint16_t external_port,
                                       uint32_t lifetime_s) {
    if (!buf || cap < 12) return 0;
    memset(buf, 0, 12);
    buf[0] = 0;   // version
    buf[1] = 1;   // opcode: map UDP
    buf[4] = (uint8_t)(internal_port >> 8);
    buf[5] = (uint8_t)internal_port;
    buf[6] = (uint8_t)(external_port >> 8);
    buf[7] = (uint8_t)external_port;
    buf[8] = (uint8_t)(lifetime_s >> 24);
    buf[9] = (uint8_t)(lifetime_s >> 16);
    buf[10] = (uint8_t)(lifetime_s >> 8);
    buf[11] = (uint8_t)lifetime_s;
    return 12;
}
// 1 = mapped (external port filled), 0 = gateway refused (result code),
// -1 = not a NAT-PMP map response.
static inline int onl_natpmp_parse_map(const uint8_t *buf, int len,
                                       uint16_t &external_port,
                                       int &result_code) {
    result_code = 0;
    external_port = 0;
    if (!buf || len < 16) return -1;
    if (buf[0] != 0 || buf[1] != 129) return -1; // version 0, opcode 1|0x80
    result_code = (buf[2] << 8) | buf[3];
    external_port = (uint16_t)((buf[10] << 8) | buf[11]);
    if (result_code != 0) return 0;
    return external_port != 0 ? 1 : 0;
}

// PCP MAP request (RFC 6887): common header + MAP payload, IPv4 client
// as IPv4-mapped IPv6. Suggested external address = all zero (any).
static inline int onl_pcp_build_map(uint8_t *buf, int cap,
                                    const uint8_t nonce[12],
                                    uint32_t client_ip,
                                    uint16_t internal_port,
                                    uint16_t external_port,
                                    uint32_t lifetime_s) {
    if (!buf || !nonce || cap < 60) return 0;
    memset(buf, 0, 60);
    buf[0] = 2; // version
    buf[1] = 1; // opcode MAP (request: R bit clear)
    buf[4] = (uint8_t)(lifetime_s >> 24);
    buf[5] = (uint8_t)(lifetime_s >> 16);
    buf[6] = (uint8_t)(lifetime_s >> 8);
    buf[7] = (uint8_t)lifetime_s;
    buf[18] = 0xFF; buf[19] = 0xFF; // ::ffff:a.b.c.d
    buf[20] = (uint8_t)(client_ip >> 24);
    buf[21] = (uint8_t)(client_ip >> 16);
    buf[22] = (uint8_t)(client_ip >> 8);
    buf[23] = (uint8_t)client_ip;
    memcpy(buf + 24, nonce, 12);
    buf[36] = 17; // protocol UDP
    buf[40] = (uint8_t)(internal_port >> 8);
    buf[41] = (uint8_t)internal_port;
    buf[42] = (uint8_t)(external_port >> 8);
    buf[43] = (uint8_t)external_port;
    return 60;
}
// 1 = mapped (assigned external ip/port filled), 0 = refused,
// -1 = not a PCP MAP response for our nonce.
static inline int onl_pcp_parse_map(const uint8_t *buf, int len,
                                    const uint8_t nonce[12],
                                    uint32_t &external_ip,
                                    uint16_t &external_port,
                                    int &result_code) {
    result_code = 0;
    external_ip = 0;
    external_port = 0;
    if (!buf || len < 60) return -1;
    if (buf[0] != 2 || buf[1] != (0x80 | 1)) return -1;
    if (nonce && memcmp(buf + 24, nonce, 12) != 0) return -1;
    result_code = buf[3];
    external_port = (uint16_t)((buf[42] << 8) | buf[43]);
    // assigned address at 44..59; IPv4-mapped form ends with the IPv4
    external_ip = ((uint32_t)buf[56] << 24) | ((uint32_t)buf[57] << 16) |
                  ((uint32_t)buf[58] << 8) | (uint32_t)buf[59];
    if (result_code != 0) return 0;
    return external_port != 0 ? 1 : 0;
}

#endif // ONLINE_H
