// Cidade Livre LAN socket layer (v2.1 test build).
//
// One non-blocking UDP socket, three platforms behind the same API:
//   Xbox 360 (no defines)      NetDll_* from <xbox360/xam/net.h>
//   Android (ANDROID)          POSIX/bionic sockets
//   Host test (HOST_TEST)      POSIX sockets
//
// IPs are uint32 in host order: (a<<24)|(b<<16)|(c<<8)|d. Every setup step
// records its result/error code in LanDiag so the menu can show exactly
// what failed on real hardware (e.g. SO_INSECURE without the privilege).
// No exceptions, no allocation after open().
#ifndef LAN_NET_H
#define LAN_NET_H

#include <cstdint>

struct LanDiag {
    int xnet_startup;    // Xbox: XNetStartup result (bypass attempt), else 0
    int xnet_fallback;   // Xbox: plain XNetStartup result if bypass failed
    int wsa_startup;     // Xbox: WSAStartup result, else 0
    int socket_err;      // error code when socket() failed, else 0
    int bind_err;        // error code binding the requested port, else 0
    int broadcast_err;   // SO_BROADCAST result/error
    int insecure_err;    // Xbox SO_INSECURE result/error (privilege-gated)
    int lan_only_err;    // Xbox SO_LAN_ONLY result/error
    int nonblock_err;    // FIONBIO / O_NONBLOCK result/error
    unsigned xnaddr_flags; // Xbox XNetGetTitleXnAddr flags, else 0
    unsigned link_status;  // Xbox XNetGetEthernetLinkStatus, else 0
    uint16_t bound_port;   // actual local port (ephemeral on bind fallback)
};

class LanNet {
public:
    LanNet();
    // Opens the UDP socket bound to `port` (0 = ephemeral). If binding the
    // requested port fails, retries on an ephemeral port (discovery still
    // works: peers reply to the source address) and records bind_err.
    // Returns true when the socket is usable. Safe to call again after
    // close(); calling while open is a no-op returning true.
    bool open(uint16_t port);
    void close();
    bool is_open() const { return sock_ >= 0; }

    // Returns bytes sent, or -1 (see last_error()).
    int send_broadcast(const uint8_t *buf, int len, uint16_t port);
    int send_to(uint32_t ip, uint16_t port, const uint8_t *buf, int len);
    // Returns bytes received (>0), 0 when nothing is waiting, -1 on error.
    int recv(uint8_t *buf, int cap, uint32_t &src_ip, uint16_t &src_port);

    uint32_t local_ip();      // 0 when unknown
    uint32_t broadcast_ip();  // subnet broadcast when known, else 255.255.255.255
    int last_error() const { return last_error_; }
    const LanDiag &diag() const { return diag_; }
    // Xbox SO_LAN_ONLY gate: on (default) the socket may only talk to
    // private/LAN addresses; online rooms must turn it off or every
    // internet sendto fails with WSAEHOSTUNREACH. No-op on POSIX.
    // Returns the setsockopt result/error (0 = applied or no-op).
    int set_lan_only(bool on);

private:
    // Xbox SOCKET is an unsigned long; POSIX fd is int. Store widened and
    // keep -1 as "closed" (INVALID_SOCKET is ~0 on Xbox, checked there).
    long long sock_;
    int last_error_;
    uint32_t local_ip_;
    uint32_t broadcast_ip_;
    LanDiag diag_;
};

// "192.168.0.10" into buf (>= 16 bytes). Returns buf.
char *lan_ip_str(uint32_t ip, char *buf, int cap);

// Minimal blocking-with-timeout TCP client for UPnP (device description
// GET + SOAP POST to the router). One request per connection:
//   TcpClient c; if (c.connect_to(ip, port, 900)) { c.send_all(...);
//   int n = c.recv_until_close(buf, cap, 900); }
// Every call is bounded by its timeout so the lobby never hangs for
// more than ~1 s per step. Xbox uses NetDll TCP (SO_INSECURE attempted,
// SO_LAN_ONLY never set: the router is on the LAN anyway).
class TcpClient {
public:
    TcpClient();
    ~TcpClient();
    bool connect_to(uint32_t ip, uint16_t port, int timeout_ms);
    bool send_all(const char *buf, int len, int timeout_ms);
    // Reads until the peer closes, cap-1 bytes, or timeout; NUL
    // terminates. Returns bytes read (may be >0 even on timeout).
    int recv_until_close(char *buf, int cap, int timeout_ms);
    void close();
    int last_error() const { return last_error_; }

private:
    long long sock_;
    int last_error_;
};

#endif // LAN_NET_H
