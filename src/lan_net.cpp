// Cidade Livre LAN socket layer -- see lan_net.h.
#include "lan_net.h"

#if defined(HOST_TEST) || defined(ANDROID) || defined(__ANDROID__)
#define LAN_POSIX 1
#include <cstdio>
#include <cstring>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#else
// Xbox: <xbox360/xam/net.h> must come before any newlib header -- newlib's
// <stdio.h> pulls in sys/select.h, whose fd_set/timeval clash with the
// Winsock types in net.h (static asserts + redefinition). So no <cstdio>/
// <cstring> here; the two libc functions used are declared directly.
#ifndef _Static_assert
#define _Static_assert static_assert // net.h C_ASSERTs, C++ spelling
#endif
#include <xbox360/xam/net.h>
extern "C" int snprintf(char *, __SIZE_TYPE__, const char *, ...);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
#endif

LanNet::LanNet()
    : sock_(-1), last_error_(0), local_ip_(0),
      broadcast_ip_(0xFFFFFFFFu) {
    memset(&diag_, 0, sizeof(diag_));
}

char *lan_ip_str(uint32_t ip, char *buf, int cap) {
    if (cap > 0)
        snprintf(buf, (__SIZE_TYPE__)cap, "%u.%u.%u.%u",
                 (unsigned)(ip >> 24) & 255u, (unsigned)(ip >> 16) & 255u,
                 (unsigned)(ip >> 8) & 255u, (unsigned)ip & 255u);
    return buf;
}

#ifdef LAN_POSIX
// ------------------------------------------------------------------- POSIX
static void posix_find_local_ip(uint32_t &ip, uint32_t &bcast) {
    ip = 0;
    bcast = 0xFFFFFFFFu;
    struct ifaddrs *list = NULL;
    if (getifaddrs(&list) != 0 || !list) return;
    for (struct ifaddrs *ifa = list; ifa; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
        if (!(ifa->ifa_flags & IFF_UP)) continue;
        if (ifa->ifa_flags & IFF_LOOPBACK) continue;
        const struct sockaddr_in *sin =
            (const struct sockaddr_in *)ifa->ifa_addr;
        uint32_t addr = ntohl(sin->sin_addr.s_addr);
        if (addr == 0) continue;
        ip = addr;
        if (ifa->ifa_netmask) {
            const struct sockaddr_in *nm =
                (const struct sockaddr_in *)ifa->ifa_netmask;
            uint32_t mask = ntohl(nm->sin_addr.s_addr);
            bcast = (addr & mask) | ~mask;
        }
        break; // first usable interface wins (Wi-Fi on the phone)
    }
    freeifaddrs(list);
}

bool LanNet::open(uint16_t port) {
    if (is_open()) return true;
    memset(&diag_, 0, sizeof(diag_));
    last_error_ = 0;
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) {
        diag_.socket_err = errno;
        last_error_ = errno;
        return false;
    }
    int one = 1;
    if (setsockopt(s, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one)) != 0)
        diag_.broadcast_err = errno;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        diag_.bind_err = errno;
        if (port != 0) { // fall back to an ephemeral port, keep going
            addr.sin_port = htons(0);
            if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
                last_error_ = errno;
                ::close(s);
                return false;
            }
        } else {
            last_error_ = errno;
            ::close(s);
            return false;
        }
    }
    struct sockaddr_in bound;
    socklen_t blen = sizeof(bound);
    if (getsockname(s, (struct sockaddr *)&bound, &blen) == 0)
        diag_.bound_port = ntohs(bound.sin_port);
    int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0 || fcntl(s, F_SETFL, flags | O_NONBLOCK) != 0)
        diag_.nonblock_err = errno;
    posix_find_local_ip(local_ip_, broadcast_ip_);
    sock_ = s;
    return true;
}

void LanNet::close() {
    if (sock_ >= 0) ::close((int)sock_);
    sock_ = -1;
}

int LanNet::send_to(uint32_t ip, uint16_t port, const uint8_t *buf, int len) {
    if (!is_open()) { last_error_ = EBADF; return -1; }
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(ip);
    addr.sin_port = htons(port);
    ssize_t n = sendto((int)sock_, buf, (size_t)len, 0,
                       (struct sockaddr *)&addr, sizeof(addr));
    if (n < 0 && (errno == EPERM || errno == EACCES)) {
        // Some sandboxes filter sendto but allow connected UDP. Same
        // datagram, same bound source port: connect, send, disconnect.
        // (Never taken on Android or a normal host, where sendto works.)
        if (connect((int)sock_, (struct sockaddr *)&addr, sizeof(addr)) == 0) {
            n = send((int)sock_, buf, (size_t)len, 0);
            int send_errno = errno;
            struct sockaddr unspec;
            memset(&unspec, 0, sizeof(unspec));
            unspec.sa_family = AF_UNSPEC;
            connect((int)sock_, &unspec, sizeof(unspec));
            if (n >= 0) return (int)n;
            last_error_ = send_errno;
            return -1;
        }
    }
    if (n < 0) { last_error_ = errno; return -1; }
    return (int)n;
}

int LanNet::send_broadcast(const uint8_t *buf, int len, uint16_t port) {
    // Limited broadcast plus the subnet-directed one: some phone/router
    // combos drop one or the other. Counted as one send by the caller.
    int n = send_to(0xFFFFFFFFu, port, buf, len);
    if (broadcast_ip_ != 0xFFFFFFFFu && broadcast_ip_ != 0)
        send_to(broadcast_ip_, port, buf, len);
    return n;
}

int LanNet::recv(uint8_t *buf, int cap, uint32_t &src_ip, uint16_t &src_port) {
    if (!is_open()) { last_error_ = EBADF; return -1; }
    struct sockaddr_in from;
    socklen_t flen = sizeof(from);
    ssize_t n = recvfrom((int)sock_, buf, (size_t)cap, 0,
                         (struct sockaddr *)&from, &flen);
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) return 0;
        last_error_ = errno;
        return -1;
    }
    src_ip = ntohl(from.sin_addr.s_addr);
    src_port = ntohs(from.sin_port);
    return (int)n;
}

uint32_t LanNet::local_ip() {
    if (local_ip_ == 0) posix_find_local_ip(local_ip_, broadcast_ip_);
    return local_ip_;
}

uint32_t LanNet::broadcast_ip() { return broadcast_ip_; }

int LanNet::set_lan_only(bool) { return 0; } // POSIX has no such gate

// ---------------------------------------------------------------- TCP (POSIX)
TcpClient::TcpClient() : sock_(-1), last_error_(0) {}
TcpClient::~TcpClient() { close(); }
void TcpClient::close() {
    if (sock_ >= 0) ::close((int)sock_);
    sock_ = -1;
}
static bool posix_wait(int fd, short events, int timeout_ms) {
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = events;
    pfd.revents = 0;
    int r;
    do { r = poll(&pfd, 1, timeout_ms); } while (r < 0 && errno == EINTR);
    return r > 0 && (pfd.revents & (events | POLLERR | POLLHUP)) != 0;
}
bool TcpClient::connect_to(uint32_t ip, uint16_t port, int timeout_ms) {
    close();
    last_error_ = 0;
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s < 0) { last_error_ = errno; return false; }
    int flags = fcntl(s, F_GETFL, 0);
    if (flags >= 0) fcntl(s, F_SETFL, flags | O_NONBLOCK);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(ip);
    addr.sin_port = htons(port);
    int r = connect(s, (struct sockaddr *)&addr, sizeof(addr));
    if (r != 0 && errno != EINPROGRESS) {
        last_error_ = errno;
        ::close(s);
        return false;
    }
    if (r != 0) {
        if (!posix_wait(s, POLLOUT, timeout_ms)) {
            last_error_ = ETIMEDOUT;
            ::close(s);
            return false;
        }
        int err = 0;
        socklen_t elen = sizeof(err);
        if (getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &elen) != 0 || err != 0) {
            last_error_ = err ? err : errno;
            ::close(s);
            return false;
        }
    }
    sock_ = s;
    return true;
}
bool TcpClient::send_all(const char *buf, int len, int timeout_ms) {
    if (sock_ < 0) { last_error_ = EBADF; return false; }
    int sent = 0;
    while (sent < len) {
        ssize_t n = send((int)sock_, buf + sent, (size_t)(len - sent), 0);
        if (n > 0) { sent += (int)n; continue; }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            if (!posix_wait((int)sock_, POLLOUT, timeout_ms)) {
                last_error_ = ETIMEDOUT;
                return false;
            }
            continue;
        }
        last_error_ = errno;
        return false;
    }
    return true;
}
int TcpClient::recv_until_close(char *buf, int cap, int timeout_ms) {
    if (sock_ < 0 || cap < 2) { last_error_ = EBADF; return 0; }
    int got = 0;
    while (got < cap - 1) {
        ssize_t n = recv((int)sock_, buf + got, (size_t)(cap - 1 - got), 0);
        if (n > 0) { got += (int)n; continue; }
        if (n == 0) break; // peer closed: complete response
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            if (!posix_wait((int)sock_, POLLIN, timeout_ms)) {
                last_error_ = ETIMEDOUT;
                break;
            }
            continue;
        }
        last_error_ = errno;
        break;
    }
    buf[got] = 0;
    return got;
}

#else
// -------------------------------------------------------------------- Xbox
// Address fields are filled byte by byte (network order in memory), so the
// code does not depend on htons/htonl being declared or on host endianness.
static void xbox_fill_addr(sockaddr_in &addr, uint32_t ip, uint16_t port) {
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    uint8_t *p = (uint8_t *)&addr.sin_port;
    p[0] = (uint8_t)(port >> 8); p[1] = (uint8_t)port;
    uint8_t *a = (uint8_t *)&addr.sin_addr.s_addr;
    a[0] = (uint8_t)(ip >> 24); a[1] = (uint8_t)(ip >> 16);
    a[2] = (uint8_t)(ip >> 8);  a[3] = (uint8_t)ip;
}
static void xbox_read_addr(const sockaddr_in &addr, uint32_t &ip,
                           uint16_t &port) {
    const uint8_t *p = (const uint8_t *)&addr.sin_port;
    port = (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
    const uint8_t *a = (const uint8_t *)&addr.sin_addr.s_addr;
    ip = ((uint32_t)a[0] << 24) | ((uint32_t)a[1] << 16) |
         ((uint32_t)a[2] << 8) | (uint32_t)a[3];
}

bool LanNet::open(uint16_t port) {
    if (is_open()) return true;
    memset(&diag_, 0, sizeof(diag_));
    last_error_ = 0;
    // XNet first: try bypass-security params (devkit-style insecure LAN),
    // fall back to defaults. Either result is recorded for the menu; a
    // failure here does not stop us trying Winsock anyway.
    XNetStartupParams params;
    memset(&params, 0, sizeof(params));
    params.cfgSizeOfStruct = (BYTE)sizeof(params);
    params.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
    diag_.xnet_startup = NetDll_XNetStartup(XNCALLER_TITLE, &params);
    if (diag_.xnet_startup != 0) {
        diag_.xnet_fallback = NetDll_XNetStartup(XNCALLER_TITLE, NULL);
    }
    WSADATA wsa;
    memset(&wsa, 0, sizeof(wsa));
    diag_.wsa_startup = NetDll_WSAStartup(XNCALLER_TITLE, 0x0202, &wsa);
    SOCKET s = NetDll_socket(XNCALLER_TITLE, AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        diag_.socket_err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        last_error_ = diag_.socket_err;
        return false;
    }
    int one = 1;
    if (NetDll_setsockopt(XNCALLER_TITLE, s, SOL_SOCKET, SO_BROADCAST,
                          (PCSTR)&one, sizeof(one)) != 0)
        diag_.broadcast_err = NetDll_WSAGetLastError(XNCALLER_TITLE);
    // Insecure + LAN-only: without the XEX_SYSTEM_INSECURE_SOCKETS
    // privilege SO_INSECURE fails with WSAEACCES on retail/RGH; record
    // and continue regardless -- the menu shows the code.
    if (NetDll_setsockopt(XNCALLER_TITLE, s, SOL_SOCKET, SO_INSECURE,
                          (PCSTR)&one, sizeof(one)) != 0)
        diag_.insecure_err = NetDll_WSAGetLastError(XNCALLER_TITLE);
    if (NetDll_setsockopt(XNCALLER_TITLE, s, SOL_SOCKET, SO_LAN_ONLY,
                          (PCSTR)&one, sizeof(one)) != 0)
        diag_.lan_only_err = NetDll_WSAGetLastError(XNCALLER_TITLE);
    sockaddr_in addr;
    xbox_fill_addr(addr, 0, port);
    if (NetDll_bind(XNCALLER_TITLE, s, (const sockaddr *)&addr,
                    sizeof(addr)) != 0) {
        diag_.bind_err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        bool ok = false;
        if (port != 0) { // ephemeral fallback, discovery still works
            xbox_fill_addr(addr, 0, 0);
            ok = NetDll_bind(XNCALLER_TITLE, s, (const sockaddr *)&addr,
                             sizeof(addr)) == 0;
        }
        if (!ok) {
            last_error_ = diag_.bind_err;
            NetDll_closesocket(XNCALLER_TITLE, s);
            return false;
        }
    }
    sockaddr_in bound;
    INT blen = sizeof(bound);
    memset(&bound, 0, sizeof(bound));
    if (NetDll_getsockname(XNCALLER_TITLE, s, (sockaddr *)&bound, &blen) == 0) {
        uint32_t ip; uint16_t bp;
        xbox_read_addr(bound, ip, bp);
        diag_.bound_port = bp;
    }
    ULONG nb = 1;
    if (NetDll_ioctlsocket(XNCALLER_TITLE, s, FIONBIO, &nb) != 0)
        diag_.nonblock_err = NetDll_WSAGetLastError(XNCALLER_TITLE);
    diag_.link_status = NetDll_XNetGetEthernetLinkStatus(XNCALLER_TITLE);
    local_ip(); // fills local_ip_ + xnaddr_flags
    sock_ = (long long)s;
    return true;
}

void LanNet::close() {
    if (sock_ >= 0)
        NetDll_closesocket(XNCALLER_TITLE, (SOCKET)sock_);
    sock_ = -1;
}

int LanNet::send_to(uint32_t ip, uint16_t port, const uint8_t *buf, int len) {
    if (!is_open()) { last_error_ = -1; return -1; }
    sockaddr_in addr;
    xbox_fill_addr(addr, ip, port);
    int n = NetDll_sendto(XNCALLER_TITLE, (SOCKET)sock_, (PCSTR)buf, len, 0,
                          (const sockaddr *)&addr, sizeof(addr));
    if (n == SOCKET_ERROR) {
        last_error_ = NetDll_WSAGetLastError(XNCALLER_TITLE);
        return -1;
    }
    return n;
}

int LanNet::send_broadcast(const uint8_t *buf, int len, uint16_t port) {
    return send_to(0xFFFFFFFFu, port, buf, len);
}

int LanNet::recv(uint8_t *buf, int cap, uint32_t &src_ip, uint16_t &src_port) {
    if (!is_open()) { last_error_ = -1; return -1; }
    sockaddr_in from;
    INT flen = sizeof(from);
    memset(&from, 0, sizeof(from));
    int n = NetDll_recvfrom(XNCALLER_TITLE, (SOCKET)sock_, (PCHAR)buf, cap, 0,
                            (sockaddr *)&from, &flen);
    if (n == SOCKET_ERROR) {
        int err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        if (err == 10035) return 0; // WSAEWOULDBLOCK: nothing waiting
        last_error_ = err;
        return -1;
    }
    xbox_read_addr(from, src_ip, src_port);
    return n;
}

uint32_t LanNet::local_ip() {
    XNADDR xn;
    memset(&xn, 0, sizeof(xn));
    diag_.xnaddr_flags = NetDll_XNetGetTitleXnAddr(XNCALLER_TITLE, &xn);
    const uint8_t *a = (const uint8_t *)&xn.ina.s_addr;
    local_ip_ = ((uint32_t)a[0] << 24) | ((uint32_t)a[1] << 16) |
                ((uint32_t)a[2] << 8) | (uint32_t)a[3];
    return local_ip_;
}

uint32_t LanNet::broadcast_ip() { return 0xFFFFFFFFu; }

int LanNet::set_lan_only(bool on) {
    if (!is_open()) return -1;
    int v = on ? 1 : 0;
    if (NetDll_setsockopt(XNCALLER_TITLE, (SOCKET)sock_, SOL_SOCKET,
                          SO_LAN_ONLY, (PCSTR)&v, sizeof(v)) != 0) {
        diag_.lan_only_err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        return diag_.lan_only_err;
    }
    diag_.lan_only_err = 0;
    return 0;
}

// ----------------------------------------------------------------- TCP (Xbox)
// fd_set in this SDK is the Winsock layout: count + array of sockets.
static bool xbox_wait(SOCKET s, bool for_write, int timeout_ms) {
    fd_set set;
    memset(&set, 0, sizeof(set));
    set.fd_count = 1;
    set.fd_array[0] = s;
    timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    int r = NetDll_select(XNCALLER_TITLE, 0, for_write ? NULL : &set,
                          for_write ? &set : NULL, NULL, &tv);
    return r > 0;
}
TcpClient::TcpClient() : sock_(-1), last_error_(0) {}
TcpClient::~TcpClient() { close(); }
void TcpClient::close() {
    if (sock_ >= 0) NetDll_closesocket(XNCALLER_TITLE, (SOCKET)sock_);
    sock_ = -1;
}
bool TcpClient::connect_to(uint32_t ip, uint16_t port, int timeout_ms) {
    close();
    last_error_ = 0;
    SOCKET s = NetDll_socket(XNCALLER_TITLE, AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        last_error_ = NetDll_WSAGetLastError(XNCALLER_TITLE);
        return false;
    }
    int one = 1;
    NetDll_setsockopt(XNCALLER_TITLE, s, SOL_SOCKET, SO_INSECURE,
                      (PCSTR)&one, sizeof(one)); // best effort (privilege)
    ULONG nb = 1;
    NetDll_ioctlsocket(XNCALLER_TITLE, s, FIONBIO, &nb);
    sockaddr_in addr;
    xbox_fill_addr(addr, ip, port);
    int r = NetDll_connect(XNCALLER_TITLE, s, (const sockaddr *)&addr,
                           sizeof(addr));
    if (r == SOCKET_ERROR) {
        int err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        if (err != 10035) { // not WSAEWOULDBLOCK: real failure
            last_error_ = err;
            NetDll_closesocket(XNCALLER_TITLE, s);
            return false;
        }
        if (!xbox_wait(s, true, timeout_ms)) {
            last_error_ = 10060; // WSAETIMEDOUT
            NetDll_closesocket(XNCALLER_TITLE, s);
            return false;
        }
        // SO_ERROR is rejected by this console (see net.h): a second
        // connect reports WSAEISCONN (10056) when the first succeeded.
        r = NetDll_connect(XNCALLER_TITLE, s, (const sockaddr *)&addr,
                           sizeof(addr));
        if (r == SOCKET_ERROR) {
            int err2 = NetDll_WSAGetLastError(XNCALLER_TITLE);
            if (err2 != 10056 && err2 != 10035) {
                last_error_ = err2;
                NetDll_closesocket(XNCALLER_TITLE, s);
                return false;
            }
        }
    }
    sock_ = (long long)s;
    return true;
}
bool TcpClient::send_all(const char *buf, int len, int timeout_ms) {
    if (sock_ < 0) { last_error_ = -1; return false; }
    int sent = 0;
    while (sent < len) {
        int n = NetDll_send(XNCALLER_TITLE, (SOCKET)sock_, buf + sent,
                            len - sent, 0);
        if (n > 0) { sent += n; continue; }
        int err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        if (n == SOCKET_ERROR && err == 10035) {
            if (!xbox_wait((SOCKET)sock_, true, timeout_ms)) {
                last_error_ = 10060;
                return false;
            }
            continue;
        }
        last_error_ = err;
        return false;
    }
    return true;
}
int TcpClient::recv_until_close(char *buf, int cap, int timeout_ms) {
    if (sock_ < 0 || cap < 2) { last_error_ = -1; return 0; }
    int got = 0;
    while (got < cap - 1) {
        int n = NetDll_recv(XNCALLER_TITLE, (SOCKET)sock_, buf + got,
                            cap - 1 - got, 0);
        if (n > 0) { got += n; continue; }
        if (n == 0) break; // peer closed
        int err = NetDll_WSAGetLastError(XNCALLER_TITLE);
        if (err == 10035) {
            if (!xbox_wait((SOCKET)sock_, false, timeout_ms)) {
                last_error_ = 10060;
                break;
            }
            continue;
        }
        last_error_ = err;
        break;
    }
    buf[got] = 0;
    return got;
}
#endif
