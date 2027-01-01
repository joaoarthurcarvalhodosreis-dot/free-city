// Cidade Livre LAN protocol -- header-only, endian-safe.
// v7 (v3.23 LAN 8 jogadores; v0.6.0 online de volta): LAN,
// online sem abrir portas (hole punch + relay) e online normal
// (direto IP:porta+codigo, UPnP) usam o MESMO protocolo v7 e a
// mesma sincronizacao host-autoritativa ate 8 jogadores.
// The host relays guest STATE/EVENT packets to the other
// guests (player slot byte in STATE/EVENT/NPC_EVENT), keeps
// per-guest wanted/arrest state and streams host-authoritative
// NPC/traffic snapshots to every guest. v6 and older peers
// are rejected by the version byte: everyone MUST run v3.23
// (old APK/XEX cannot connect).
//
// Xbox 360 is big-endian, Android/host are little-endian, so every field is
// packed byte by byte in big-endian (network) order; no struct is ever cast
// onto the wire. Packet layout:
//
//   0..3   magic "CLLV"
//   4      protocol version (7)
//   5      message type (LanMsgType)
//   6..7   payload length, u16 BE
//   8..11  sequence number, u32 BE (per sender, wraps)
//   12..15 sender id, u32 BE (random per session)
//   16..   payload (payload length bytes)
//   last 2 CRC-16/CCITT-FALSE over everything before it, u16 BE
//
// Floats are quantized to scaled integers (positions in centimetres,
// velocities in cm/s, angles in milliradians, unit vectors x1000) so a
// STATE packet stays well under 200 bytes. Decoders validate magic,
// version, lengths and CRC, and clamp every field to a sane range:
// malformed or hostile packets are ignored, never trusted.
#ifndef LAN_PROTO_H
#define LAN_PROTO_H

#include <cstdint>
#include <cstring>
#include <cmath>

static const uint16_t LAN_PORT = 27960;
static const uint8_t LAN_PROTO_VERSION = 7; // v3.23: LAN 8 players, online removido
static const int LAN_MAX_PLAYERS = 8; // host + 7 convidados
static const int LAN_MAX_PACKET = 256; // hard cap; STATE 70 B, snapshot chunk <=182 B

enum LanMsgType {
    LAN_MSG_SEARCH = 1, // joiner -> broadcast: looking for a room
    LAN_MSG_BEACON = 2, // host -> broadcast 2 Hz + unicast reply to SEARCH
    LAN_MSG_JOIN = 3,   // joiner -> host unicast
    LAN_MSG_ACCEPT = 4, // host -> joiner unicast
    LAN_MSG_FULL = 5,   // sala cheia (8) ou versao diferente
    LAN_MSG_STATE = 6,  // 20 Hz player state (also the heartbeat)
    LAN_MSG_EVENT = 7,  // shot / throwable / rocket / horn / kill
    LAN_MSG_PING = 8,
    LAN_MSG_PONG = 9,
    LAN_MSG_BYE = 10,
    LAN_MSG_SNAPSHOT = 12, // host -> guests NPC/traffic chunk (<=8)
    LAN_MSG_NPC_EVENT = 13, // NPC shot/damage/death/reward/crime/banco
    LAN_MSG_ROSTER = 14,  // host -> guests: quem esta na sala (slots)
    LAN_MSG_JOIN_CODE = 15, // online guest -> host: payload = codigo u16
    LAN_MSG_PUNCH = 16    // hole punch probe (abre o NAT dos dois lados)
};

// flags + player_count + slot. BEACON: count = jogadores na
// sala, slot = LAN_MAX_PLAYERS. ACCEPT: slot = seu numero
// (1..7; host e 0). FULL: flags = motivo. ROSTER: flags =
// mascara de slots ocupados (bits 0..7), count = total.
static const uint8_t LAN_FLAG_HAS_PEER = 0x01; // beacon: sala com gente
static const uint8_t LAN_FULL_ROOM = 0x02;     // FULL: 8/8
static const uint8_t LAN_FULL_VERSION = 0x04;  // FULL: versao diferente
static const uint8_t LAN_FULL_BAD_CODE = 0x08; // FULL: codigo errado
static const int LAN_SIMPLE_PAYLOAD = 3;       // flags + count + slot

static inline int lanp_pack_simple(uint8_t *p, int cap, uint8_t flags,
                                   uint8_t count, uint8_t slot) {
    if (cap < LAN_SIMPLE_PAYLOAD) return 0;
    p[0] = flags; p[1] = count; p[2] = slot;
    return LAN_SIMPLE_PAYLOAD;
}
static inline bool lanp_unpack_simple(const uint8_t *p, int len,
                                      uint8_t &flags, uint8_t &count,
                                      uint8_t &slot) {
    if (!p || len < LAN_SIMPLE_PAYLOAD) return false;
    flags = p[0]; count = p[1]; slot = p[2];
    return true;
}
// Peek magic+version without full decode: lets the lobby say
// "versao diferente" when an old build (v6-) is on the LAN
// instead of silently ignoring it. Returns version or -1.
static inline int lanp_peek_version(const uint8_t *buf, int len) {
    if (!buf || len < 18) return -1;
    if (buf[0] != 'C' || buf[1] != 'L' || buf[2] != 'L' || buf[3] != 'V')
        return -1;
    return buf[4];
}

// Player modes carried in STATE.
enum LanMode { LAN_MODE_FOOT = 0, LAN_MODE_VEHICLE = 1, LAN_MODE_HELI = 2 };
// STATE flag bits.
static const uint8_t LAN_SF_AIMING = 0x01;
static const uint8_t LAN_SF_CROUCH = 0x02;
static const uint8_t LAN_SF_DEAD = 0x04;
static const uint8_t LAN_SF_NITRO = 0x08; // v3.1 nitro flame on peer car
static const uint8_t LAN_SF_HOLSTERED = 0x10; // v3.4 weapon put away
static const uint8_t LAN_SF_SIREN = 0x20;     // v3.14 police siren on
static const uint8_t LAN_SF_PASSENGER = 0x40; // v1.2.19 carona no carro do outro

// EVENT kinds. Weapon ids match WeaponId in main.cpp (0..14);
// 22 soco, 23 faca arremessada, 24 C4, 25 RPG, 26 heli, 27 foguete.
enum LanEventKind {
    LAN_EV_SHOT = 0,      // hitscan: origin + unit dir + damage
    LAN_EV_PROJECTILE = 1,// throwable/rocket: origin + velocity, kind=weapon
    LAN_EV_HORN = 2,
    LAN_EV_KILL = 3       // sender was killed by the peer (kill feed)
};
// v3.23: heli/foguete fora do espaco de armas do jogador
// (exclusivas ocupam 12..14).
static const uint8_t LAN_WEAPON_HELI_GUN = 26; // v3.23 fora das armas 0..14
static const uint8_t LAN_WEAPON_ROCKET = 27; // idem (11 = faca)

// ------------------------------------------------------------ byte packing
static inline void lanp_put_u16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v;
}
static inline void lanp_put_i16(uint8_t *p, int16_t v) {
    lanp_put_u16(p, (uint16_t)v);
}
static inline void lanp_put_u32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}
static inline void lanp_put_i32(uint8_t *p, int32_t v) {
    lanp_put_u32(p, (uint32_t)v);
}
static inline uint16_t lanp_get_u16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}
static inline int16_t lanp_get_i16(const uint8_t *p) {
    return (int16_t)lanp_get_u16(p);
}
static inline uint32_t lanp_get_u32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
static inline int32_t lanp_get_i32(const uint8_t *p) {
    return (int32_t)lanp_get_u32(p);
}

// CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF).
static inline uint16_t lanp_crc16(const uint8_t *data, int len) {
    uint16_t crc = 0xFFFFu;
    for (int i = 0; i < len; i++) {
        crc = (uint16_t)(crc ^ ((uint16_t)data[i] << 8));
        for (int b = 0; b < 8; b++)
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u)
                                  : (uint16_t)(crc << 1);
    }
    return crc;
}

static inline float lanp_clampf(float v, float a, float b) {
    if (!(v >= a)) return a; // also catches NaN
    return v > b ? b : v;
}
static inline int32_t lanp_q32(float v, float scale, float lo, float hi) {
    return (int32_t)lroundf(lanp_clampf(v, lo, hi) * scale);
}
static inline int16_t lanp_q16(float v, float scale, float lo, float hi) {
    return (int16_t)lroundf(lanp_clampf(v, lo, hi) * scale);
}
static inline float lanp_wrap_pi(float a) {
    const float PI = 3.14159265358979323846f;
    a = fmodf(a, 2.0f * PI);
    if (a > PI) a -= 2.0f * PI;
    if (a < -PI) a += 2.0f * PI;
    return a;
}

// ------------------------------------------------------------ packet frame
struct LanHeader {
    uint8_t type;
    uint32_t seq;
    uint32_t sender;
    const uint8_t *payload; // points into the receive buffer
    int payload_len;
};

// Builds a full packet in buf. Returns total length, or 0 if it does not fit.
static inline int lanp_encode(uint8_t *buf, int cap, uint8_t type,
                              uint32_t seq, uint32_t sender,
                              const uint8_t *payload, int payload_len) {
    if (!buf || payload_len < 0 || payload_len > LAN_MAX_PACKET - 18) return 0;
    int total = 16 + payload_len + 2;
    if (total > cap) return 0;
    buf[0] = 'C'; buf[1] = 'L'; buf[2] = 'L'; buf[3] = 'V';
    buf[4] = LAN_PROTO_VERSION;
    buf[5] = type;
    lanp_put_u16(buf + 6, (uint16_t)payload_len);
    lanp_put_u32(buf + 8, seq);
    lanp_put_u32(buf + 12, sender);
    if (payload_len > 0) memcpy(buf + 16, payload, (size_t)payload_len);
    lanp_put_u16(buf + 16 + payload_len, lanp_crc16(buf, 16 + payload_len));
    return total;
}

// Validates and splits a received packet. False = ignore it.
static inline bool lanp_decode(const uint8_t *buf, int len, LanHeader &out) {
    if (!buf || len < 18 || len > LAN_MAX_PACKET) return false;
    if (buf[0] != 'C' || buf[1] != 'L' || buf[2] != 'L' || buf[3] != 'V')
        return false;
    if (buf[4] != LAN_PROTO_VERSION) return false;
    int payload_len = lanp_get_u16(buf + 6);
    if (16 + payload_len + 2 != len) return false;
    if (lanp_get_u16(buf + 16 + payload_len) !=
        lanp_crc16(buf, 16 + payload_len))
        return false;
    out.type = buf[5];
    out.seq = lanp_get_u32(buf + 8);
    out.sender = lanp_get_u32(buf + 12);
    out.payload = buf + 16;
    out.payload_len = payload_len;
    return true;
}

// ------------------------------------------------------------ STATE payload
// Fixed 58-byte payload (v7 appends slot/interior/banco):
//   u8 mode, u8 weapon, u8 flags, u8 hp, u8 armor, u8 veh_type
//   i32 x,y,z (cm)          i16 vx,vy,vz (cm/s)
//   i16 yaw, cam_pitch (mrad, wrapped)
//   i16 veh_yaw (mrad)      i16 veh_speed (cm/s)  u8 veh_hp
//   u8 clock_q (v2.7 day/night: game hour x10, 0..239; was pad)
//   u32 veh_color (0xRRGGBB)
//   i16 heli_pitch, heli_roll, rotor, walk_phase (mrad, wrapped)
//   u8 veh_mods (wheels/engine/brakes/armour/nitro bits, v3.1)
//   u8 weather (state 0..3 | 0x80 lightning flash, host wins)
//   u8 weather_intensity x255, u8 weather_cloud x255
//   u8 wanted_q (heat x20, 0..100; host sends the GUEST's heat
//      to the guest so both HUDs show their own stars)
//   u8 dist_a (v3.19: district idx | event<<3, host->guest;
//      was pad, old peers ignore it, protocol stays v6)
//   u8 dist_b (v3.19: district conflict 0..100)
//   u8 slot (0 host, 1..7 convidados), u8 interior (0 rua,
//      8 banco...), u8 bank_stage, u8 bank_t (s restantes),
//   u8 bank_floor, u8 pad
static const int LAN_STATE_PAYLOAD = 58;

struct LanState {
    uint8_t mode, weapon, flags, hp, armor, veh_type;
    float x, y, z;
    float vx, vy, vz;
    float yaw, cam_pitch;
    float veh_yaw, veh_speed;
    uint8_t veh_hp;
    uint32_t veh_color;
    float heli_pitch, heli_roll, rotor, walk_phase;
    uint8_t veh_mods; // v3.1 tuning bits (visual on the peer)
    uint8_t clock_q; // v2.7: sender game clock, hour*10 (host wins)
    uint8_t weather; // v3.14: state 0..3 | 0x80 flash (host wins)
    uint8_t weather_intensity; // x255
    uint8_t weather_cloud;     // x255
    uint8_t wanted_q;          // heat x20 (host -> guest authoritative)
    uint8_t dist_a;            // v3.19 district idx | event<<3
    uint8_t dist_b;            // v3.19 district conflict 0..100
    uint8_t slot;              // v3.23 jogador 0..7
    uint8_t interior;          // v3.23 0 rua, 8 banco, 20 metro...
    uint8_t bank_stage;        // v3.23 0 fechado 1 assalto 2 fuga
    uint8_t bank_t;            // v3.23 segundos p/ cofre abrir
    uint8_t bank_floor;        // v3.23 andar 0..2
};

static inline int lanp_pack_state(uint8_t *p, int cap, const LanState &s) {
    if (cap < LAN_STATE_PAYLOAD) return 0;
    p[0] = s.mode; p[1] = s.weapon; p[2] = s.flags;
    p[3] = s.hp;   p[4] = s.armor;  p[5] = s.veh_type;
    lanp_put_i32(p + 6,  lanp_q32(s.x, 100.0f, -1000.0f, 1000.0f));
    lanp_put_i32(p + 10, lanp_q32(s.y, 100.0f, -100.0f, 500.0f));
    lanp_put_i32(p + 14, lanp_q32(s.z, 100.0f, -1000.0f, 1000.0f));
    lanp_put_i16(p + 18, lanp_q16(s.vx, 100.0f, -300.0f, 300.0f));
    lanp_put_i16(p + 20, lanp_q16(s.vy, 100.0f, -300.0f, 300.0f));
    lanp_put_i16(p + 22, lanp_q16(s.vz, 100.0f, -300.0f, 300.0f));
    lanp_put_i16(p + 24, lanp_q16(lanp_wrap_pi(s.yaw), 1000.0f, -3.2f, 3.2f));
    lanp_put_i16(p + 26, lanp_q16(s.cam_pitch, 1000.0f, -1.6f, 1.6f));
    lanp_put_i16(p + 28, lanp_q16(lanp_wrap_pi(s.veh_yaw), 1000.0f, -3.2f, 3.2f));
    lanp_put_i16(p + 30, lanp_q16(s.veh_speed, 100.0f, -300.0f, 300.0f));
    p[32] = s.veh_hp; p[33] = s.clock_q > 239 ? 239 : s.clock_q;
    lanp_put_u32(p + 34, s.veh_color & 0xFFFFFFu);
    lanp_put_i16(p + 38, lanp_q16(s.heli_pitch, 1000.0f, -1.6f, 1.6f));
    lanp_put_i16(p + 40, lanp_q16(s.heli_roll, 1000.0f, -1.6f, 1.6f));
    lanp_put_i16(p + 42, lanp_q16(lanp_wrap_pi(s.rotor), 1000.0f, -3.2f, 3.2f));
    // walk_phase is a cycle counter, not an angle: keep the fractional
    // cycle (sin(phase) is what the renderer uses, period 2*pi).
    float cyc = fmodf(s.walk_phase, 6.283185307f);
    if (cyc < 0) cyc += 6.283185307f;
    p[44] = (uint8_t)lroundf(cyc / 6.283185307f * 255.0f);
    p[45] = s.veh_mods;
    p[46] = (uint8_t)((s.weather & 0x03u) | (s.weather & 0x80u));
    p[47] = s.weather_intensity;
    p[48] = s.weather_cloud;
    p[49] = s.wanted_q > 100 ? 100 : s.wanted_q;
    p[50] = s.dist_a; p[51] = s.dist_b;
    p[52] = s.slot; p[53] = s.interior;
    p[54] = s.bank_stage; p[55] = s.bank_t;
    p[56] = s.bank_floor; p[57] = 0;
    return LAN_STATE_PAYLOAD;
}

static inline bool lanp_unpack_state(const uint8_t *p, int len, LanState &s) {
    if (!p || len != LAN_STATE_PAYLOAD) return false;
    s.mode = p[0] <= (uint8_t)LAN_MODE_HELI ? p[0] : (uint8_t)LAN_MODE_FOOT;
    s.weapon = p[1] <= 15 ? p[1] : 0; // v7: exclusivas 12..14, fuzil 15
    s.flags = p[2] & (LAN_SF_AIMING | LAN_SF_CROUCH | LAN_SF_DEAD |
                      LAN_SF_NITRO | LAN_SF_HOLSTERED | LAN_SF_SIREN |
                      LAN_SF_PASSENGER);
    s.hp = p[3] > 100 ? 100 : p[3];
    s.armor = p[4] > 100 ? 100 : p[4];
    s.veh_type = p[5] < 16 ? p[5] : 0; // v7: SUV/picape/taxi/conversivel
    s.x = lanp_clampf(lanp_get_i32(p + 6) / 100.0f, -1000.0f, 1000.0f);
    s.y = lanp_clampf(lanp_get_i32(p + 10) / 100.0f, -100.0f, 500.0f);
    s.z = lanp_clampf(lanp_get_i32(p + 14) / 100.0f, -1000.0f, 1000.0f);
    s.vx = lanp_get_i16(p + 18) / 100.0f;
    s.vy = lanp_get_i16(p + 20) / 100.0f;
    s.vz = lanp_get_i16(p + 22) / 100.0f;
    s.yaw = lanp_get_i16(p + 24) / 1000.0f;
    s.cam_pitch = lanp_get_i16(p + 26) / 1000.0f;
    s.veh_yaw = lanp_get_i16(p + 28) / 1000.0f;
    s.veh_speed = lanp_get_i16(p + 30) / 100.0f;
    s.veh_hp = p[32] > 100 ? 100 : p[32];
    s.clock_q = p[33] > 239 ? 239 : p[33];
    s.veh_color = lanp_get_u32(p + 34) & 0xFFFFFFu;
    s.heli_pitch = lanp_get_i16(p + 38) / 1000.0f;
    s.heli_roll = lanp_get_i16(p + 40) / 1000.0f;
    s.rotor = lanp_get_i16(p + 42) / 1000.0f;
    s.walk_phase = p[44] / 255.0f * 6.283185307f;
    s.veh_mods = p[45];
    s.weather = (uint8_t)((p[46] & 0x03u) | (p[46] & 0x80u));
    s.weather_intensity = p[47];
    s.weather_cloud = p[48];
    s.wanted_q = p[49] > 100 ? 100 : p[49];
    s.dist_a = p[50]; s.dist_b = p[51] > 100 ? 100 : p[51];
    s.slot = p[52] < LAN_MAX_PLAYERS ? p[52] : 0;
    s.interior = p[53] <= 21 ? p[53] : 0;
    s.bank_stage = p[54] <= 2 ? p[54] : 0;
    s.bank_t = p[55];
    s.bank_floor = p[56] <= 2 ? p[56] : 0;
    return true;
}

// ------------------------------------------------------------ EVENT payload
// Fixed 26-byte payload:
//   u8 kind, u8 weapon, u16 damage x10
//   i32 ox,oy,oz (cm)   i16 dx,dy,dz (unit dir x1000, or velocity cm/s)
static const int LAN_EVENT_PAYLOAD = 26;

struct LanEvent {
    uint8_t kind, weapon;
    uint8_t src_slot, dst_slot; // v3.23 (dst 255 = todos)
    float damage;
    float ox, oy, oz;
    float dx, dy, dz; // shot: unit direction; projectile: velocity m/s
};

static inline int lanp_pack_event(uint8_t *p, int cap, const LanEvent &e) {
    if (cap < LAN_EVENT_PAYLOAD) return 0;
    p[0] = e.kind; p[1] = e.weapon;
    lanp_put_u16(p + 2, (uint16_t)lroundf(
        lanp_clampf(e.damage, 0.0f, 1000.0f) * 10.0f));
    lanp_put_i32(p + 4,  lanp_q32(e.ox, 100.0f, -1000.0f, 1000.0f));
    lanp_put_i32(p + 8,  lanp_q32(e.oy, 100.0f, -100.0f, 500.0f));
    lanp_put_i32(p + 12, lanp_q32(e.oz, 100.0f, -1000.0f, 1000.0f));
    if (e.kind == LAN_EV_PROJECTILE) {
        lanp_put_i16(p + 16, lanp_q16(e.dx, 100.0f, -300.0f, 300.0f));
        lanp_put_i16(p + 18, lanp_q16(e.dy, 100.0f, -300.0f, 300.0f));
        lanp_put_i16(p + 20, lanp_q16(e.dz, 100.0f, -300.0f, 300.0f));
    } else {
        lanp_put_i16(p + 16, lanp_q16(e.dx, 1000.0f, -1.0f, 1.0f));
        lanp_put_i16(p + 18, lanp_q16(e.dy, 1000.0f, -1.0f, 1.0f));
        lanp_put_i16(p + 20, lanp_q16(e.dz, 1000.0f, -1.0f, 1.0f));
    }
    p[22] = 0; p[23] = 0;
    p[24] = e.src_slot; p[25] = e.dst_slot;
    return LAN_EVENT_PAYLOAD;
}

static inline bool lanp_unpack_event(const uint8_t *p, int len, LanEvent &e) {
    if (!p || len != LAN_EVENT_PAYLOAD) return false;
    if (p[0] > LAN_EV_KILL) return false;
    e.kind = p[0];
    e.weapon = p[1];
    e.damage = lanp_get_u16(p + 2) / 10.0f;
    if (e.damage > 200.0f) e.damage = 200.0f; // sanity cap vs bad peers
    e.ox = lanp_clampf(lanp_get_i32(p + 4) / 100.0f, -1000.0f, 1000.0f);
    e.oy = lanp_clampf(lanp_get_i32(p + 8) / 100.0f, -100.0f, 500.0f);
    e.oz = lanp_clampf(lanp_get_i32(p + 12) / 100.0f, -1000.0f, 1000.0f);
    float scale = e.kind == LAN_EV_PROJECTILE ? 100.0f : 1000.0f;
    e.dx = lanp_get_i16(p + 16) / scale;
    e.dy = lanp_get_i16(p + 18) / scale;
    e.dz = lanp_get_i16(p + 20) / scale;
    e.src_slot = p[24] < LAN_MAX_PLAYERS ? p[24] : 0;
    e.dst_slot = p[25];
    return true;
}

// ------------------------------------------------------------ PING/PONG
// Payload: u32 token, u32 sender clock ms (echoed back untouched).
static const int LAN_PING_PAYLOAD = 8;
static inline int lanp_pack_ping(uint8_t *p, int cap, uint32_t token,
                                 uint32_t clock_ms) {
    if (cap < LAN_PING_PAYLOAD) return 0;
    lanp_put_u32(p, token);
    lanp_put_u32(p + 4, clock_ms);
    return LAN_PING_PAYLOAD;
}
static inline bool lanp_unpack_ping(const uint8_t *p, int len,
                                    uint32_t &token, uint32_t &clock_ms) {
    if (!p || len != LAN_PING_PAYLOAD) return false;
    token = lanp_get_u32(p);
    clock_ms = lanp_get_u32(p + 4);
    return true;
}


// ------------------------------------------------------------ SNAPSHOT
// v3.14 host-authoritative NPC/traffic sync. The host sends
// chunks of at most 8 entities, 10 rounds/s, nearest-to-either
// player first with a rotating tail so far entities still
// refresh. Payload: u16 tick, u8 count, u8 flags, then count
// fixed 20-byte records:
//   u8 cls (0 ped, 1 vehicle, 2 tank, 3 police heli)
//   u8 slot, u8 generation (slot reuse bumps it), u8 type
//      (PedKind / VehicleType / 0)
//   u8 flags, u8 hp_pct, u8 extra, u8 yaw (byte angle)
//   i16 x, z in 4 cm units (clamp +-640 m: covers the boat
//      ring at CITY_HALF+172=604 m; int16 cm would cap at 327 m)
//   i16 y in cm, i8 vx, i8 vz in 0.5 m/s, u16 colour RGB565
// extra: ped walk phase byte; vehicle mods low 6 bits + steer
// 2 bits (0 left, 1 centre, 2 right); tank turret yaw byte;
// police heli rotor byte. flags per class below; LAN_EF_DEAD
// marks a tombstone (died/despawned/taken: guest deletes the
// replica with that slot+generation).
static const int LAN_SNAP_MAX_ENT = 8;
static const int LAN_SNAP_HEADER = 4;
static const int LAN_SNAP_RECORD = 20;
static const int LAN_SNAP_MAX_PAYLOAD =
    LAN_SNAP_HEADER + LAN_SNAP_MAX_ENT * LAN_SNAP_RECORD; // 164
enum LanEntClass {
    LAN_ENT_PED = 0, LAN_ENT_VEHICLE = 1,
    LAN_ENT_TANK = 2, LAN_ENT_POLICE_HELI = 3,
    LAN_ENT_BANKGUARD = 4 // v3.23 guardas do banco (host)
};
// ped flags
static const uint8_t LAN_EF_FLEEING = 0x01;
static const uint8_t LAN_EF_SHOOTING = 0x02;
static const uint8_t LAN_EF_CROUCH = 0x04;
// vehicle flags
static const uint8_t LAN_EF_TRAFFIC = 0x01;
static const uint8_t LAN_EF_BURNING = 0x02;
static const uint8_t LAN_EF_SIREN = 0x04;
static const uint8_t LAN_EF_BRAKE = 0x08;
static const uint8_t LAN_EF_IND_LEFT = 0x10;
static const uint8_t LAN_EF_IND_RIGHT = 0x20;
static const uint8_t LAN_EF_ENGINE = 0x40;
static const uint8_t LAN_EF_DEAD = 0x80; // tombstone, every class
// slot bounds the decoder accepts (game pools: 48 peds, 36 veh)
static const int LAN_SNAP_SLOT_MAX[5] = {48, 44, 2, 1, 8};

struct LanSnapEnt {
    uint8_t cls, slot, gen, type, flags, hp_pct, extra;
    float x, y, z, yaw, vx, vz;
    uint32_t color; // 0xRRGGBB (RGB565 on the wire)
};

static inline uint16_t lanp_color565(uint32_t c) {
    return (uint16_t)(((c >> 19) & 0x1Fu) << 11 |
                      ((c >> 10) & 0x3Fu) << 5 |
                      ((c >> 3) & 0x1Fu));
}
static inline uint32_t lanp_color888(uint16_t c) {
    uint32_t r = (c >> 11) & 0x1Fu, g = (c >> 5) & 0x3Fu, b = c & 0x1Fu;
    return ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) |
           (b << 3 | b >> 2);
}
static inline uint8_t lanp_yaw_byte(float yaw) {
    float a = fmodf(yaw, 6.283185307f);
    if (a < 0) a += 6.283185307f;
    return (uint8_t)lroundf(a / 6.283185307f * 255.0f);
}
static inline float lanp_byte_yaw(uint8_t b) {
    return b / 255.0f * 6.283185307f; // 0..2pi; wrap handled by caller
}

static inline int lanp_pack_snapshot(uint8_t *p, int cap, uint16_t tick,
                                     const LanSnapEnt *ents, int count) {
    if (!p || !ents || count < 0 || count > LAN_SNAP_MAX_ENT) return 0;
    int total = LAN_SNAP_HEADER + count * LAN_SNAP_RECORD;
    if (cap < total) return 0;
    lanp_put_u16(p, tick);
    p[2] = (uint8_t)count;
    p[3] = 0;
    for (int i = 0; i < count; i++) {
        const LanSnapEnt &e = ents[i];
        uint8_t *r = p + LAN_SNAP_HEADER + i * LAN_SNAP_RECORD;
        r[0] = e.cls; r[1] = e.slot; r[2] = e.gen; r[3] = e.type;
        r[4] = e.flags;
        r[5] = e.hp_pct > 100 ? 100 : e.hp_pct;
        r[6] = e.extra;
        r[7] = lanp_yaw_byte(e.yaw);
        lanp_put_i16(r + 8, lanp_q16(e.x, 25.0f, -640.0f, 640.0f));
        lanp_put_i16(r + 10, lanp_q16(e.z, 25.0f, -640.0f, 640.0f));
        lanp_put_i16(r + 12, lanp_q16(e.y, 100.0f, -10.0f, 100.0f));
        r[14] = (uint8_t)(int8_t)lroundf(
            lanp_clampf(e.vx, -63.5f, 63.5f) * 2.0f);
        r[15] = (uint8_t)(int8_t)lroundf(
            lanp_clampf(e.vz, -63.5f, 63.5f) * 2.0f);
        lanp_put_u16(r + 16, lanp_color565(e.color));
        r[18] = 0; r[19] = 0;
    }
    return total;
}

// False = malformed chunk, ignore it whole. Every field of a
// valid chunk is clamped to a sane range.
static inline bool lanp_unpack_snapshot(const uint8_t *p, int len,
                                        uint16_t &tick,
                                        LanSnapEnt *ents, int &count) {
    if (!p || !ents || len < LAN_SNAP_HEADER ||
        len > LAN_SNAP_MAX_PAYLOAD)
        return false;
    int n = p[2];
    if (n > LAN_SNAP_MAX_ENT) return false;
    if (len != LAN_SNAP_HEADER + n * LAN_SNAP_RECORD) return false;
    tick = lanp_get_u16(p);
    count = n;
    for (int i = 0; i < n; i++) {
        const uint8_t *r = p + LAN_SNAP_HEADER + i * LAN_SNAP_RECORD;
        LanSnapEnt &e = ents[i];
        if (r[0] > LAN_ENT_BANKGUARD) return false;
        e.cls = r[0];
        if (r[1] >= LAN_SNAP_SLOT_MAX[e.cls]) return false;
        e.slot = r[1]; e.gen = r[2];
        // type bounds: PedKind 0..4 (ally never syncs), VehicleType 0..15
        if (e.cls == LAN_ENT_PED && r[3] > 4) return false;
        if (e.cls == LAN_ENT_VEHICLE && r[3] > 15) return false;
        e.type = r[3];
        e.flags = r[4];
        e.hp_pct = r[5] > 100 ? 100 : r[5];
        e.extra = r[6];
        e.yaw = lanp_byte_yaw(r[7]);
        e.x = lanp_clampf(lanp_get_i16(r + 8) / 25.0f, -640.0f, 640.0f);
        e.z = lanp_clampf(lanp_get_i16(r + 10) / 25.0f, -640.0f, 640.0f);
        e.y = lanp_clampf(lanp_get_i16(r + 12) / 100.0f, -10.0f, 100.0f);
        e.vx = (int8_t)r[14] / 2.0f;
        e.vz = (int8_t)r[15] / 2.0f;
        e.color = lanp_color888(lanp_get_u16(r + 16));
    }
    return true;
}

// ------------------------------------------------------------ NPC EVENT
// Fixed 30-byte payload, both directions:
//   u8 kind, u8 cls, u8 slot, u8 gen, u8 weapon, u8 flags
//   u16 amount x10 (damage / reward $ / heat delta)
//   i32 ox,oy,oz (cm)  i16 dx,dy,dz (unit dir x1000, or
//   velocity cm/s for NPC_PROJECTILE)
enum LanNpcEventKind {
    LAN_NE_NPC_SHOT = 0,     // host->guest: tracer + sound only
    LAN_NE_NPC_DAMAGE = 1,   // guest->host: guest hurt this entity
    LAN_NE_NPC_DEATH = 2,    // host->guest: burst + drop replica
    LAN_NE_REWARD = 3,       // host->guest: money (weapon = msg code)
    LAN_NE_PLAYER_DAMAGE = 4,// host->guest: NPC hurt the guest
    LAN_NE_CRIME = 5,        // guest->host: heat delta (amount)
    LAN_NE_TAKE_VEHICLE = 6, // guest->host: guest entered it, despawn
    LAN_NE_BRIBE = 7,        // guest->host: corrupt bribe paid
    LAN_NE_WANTED_CLEAR = 8, // guest->host: died/arrested, heat = 0
    LAN_NE_NPC_PROJECTILE = 9,// host->guest: tank shell visual+boom
    LAN_NE_RECRUIT = 10,     // guest->host: civ became guest ally
    LAN_NE_PARKED_TAKEN = 11,// either: parked prop idx in ox (cm=idx)
    LAN_NE_ARREST = 12,      // host->guest: police arrested the guest
    LAN_NE_BANK = 13         // banco: guest pede / host anuncia etapa
};
// NPC_DAMAGE source flags
static const uint8_t LAN_NF_EXPLOSION = 0x01;
static const uint8_t LAN_NF_RUNOVER = 0x02;
static const uint8_t LAN_NF_ALLY = 0x04;
static const uint8_t LAN_NF_COLLISION = 0x08;
static const int LAN_NPC_EVENT_PAYLOAD = 30;

struct LanNpcEvent {
    uint8_t kind, cls, slot, gen, weapon, flags;
    uint8_t src_slot, dst_slot; // v3.23 (dst 255 = todos)
    float amount;
    float ox, oy, oz;
    float dx, dy, dz;
};

static inline int lanp_pack_npc_event(uint8_t *p, int cap,
                                      const LanNpcEvent &e) {
    if (cap < LAN_NPC_EVENT_PAYLOAD) return 0;
    p[0] = e.kind; p[1] = e.cls; p[2] = e.slot; p[3] = e.gen;
    p[4] = e.weapon; p[5] = e.flags;
    lanp_put_u16(p + 6, (uint16_t)lroundf(
        lanp_clampf(e.amount, 0.0f, 6000.0f) * 10.0f));
    lanp_put_i32(p + 8,  lanp_q32(e.ox, 100.0f, -1000.0f, 1000.0f));
    lanp_put_i32(p + 12, lanp_q32(e.oy, 100.0f, -100.0f, 500.0f));
    lanp_put_i32(p + 16, lanp_q32(e.oz, 100.0f, -1000.0f, 1000.0f));
    if (e.kind == LAN_NE_NPC_PROJECTILE) {
        lanp_put_i16(p + 20, lanp_q16(e.dx, 100.0f, -300.0f, 300.0f));
        lanp_put_i16(p + 22, lanp_q16(e.dy, 100.0f, -300.0f, 300.0f));
        lanp_put_i16(p + 24, lanp_q16(e.dz, 100.0f, -300.0f, 300.0f));
    } else {
        lanp_put_i16(p + 20, lanp_q16(e.dx, 1000.0f, -1.0f, 1.0f));
        lanp_put_i16(p + 22, lanp_q16(e.dy, 1000.0f, -1.0f, 1.0f));
        lanp_put_i16(p + 24, lanp_q16(e.dz, 1000.0f, -1.0f, 1.0f));
    }
    p[26] = 0; p[27] = 0;
    p[28] = e.src_slot; p[29] = e.dst_slot;
    return LAN_NPC_EVENT_PAYLOAD;
}

static inline bool lanp_unpack_npc_event(const uint8_t *p, int len,
                                         LanNpcEvent &e) {
    if (!p || len != LAN_NPC_EVENT_PAYLOAD) return false;
    if (p[0] > LAN_NE_BANK) return false;
    if (p[1] > LAN_ENT_BANKGUARD) return false;
    e.kind = p[0]; e.cls = p[1]; e.slot = p[2]; e.gen = p[3];
    e.weapon = p[4]; e.flags = p[5];
    e.amount = lanp_get_u16(p + 6) / 10.0f;
    if (e.amount > 6000.0f) e.amount = 6000.0f;
    e.ox = lanp_clampf(lanp_get_i32(p + 8) / 100.0f, -1000.0f, 1000.0f);
    e.oy = lanp_clampf(lanp_get_i32(p + 12) / 100.0f, -100.0f, 500.0f);
    e.oz = lanp_clampf(lanp_get_i32(p + 16) / 100.0f, -1000.0f, 1000.0f);
    float scale = e.kind == LAN_NE_NPC_PROJECTILE ? 100.0f : 1000.0f;
    e.dx = lanp_get_i16(p + 20) / scale;
    e.dy = lanp_get_i16(p + 22) / scale;
    e.dz = lanp_get_i16(p + 24) / scale;
    e.src_slot = p[28] < LAN_MAX_PLAYERS ? p[28] : 0;
    e.dst_slot = p[29];
    return true;
}


// ---------------------------------------------------------- relay wrapper
// v0.6.0 relay ("tunel"): todos conectam PARA FORA num relay UDP
// (relay/cidade-livre-relay.py ou CidadeLivre-Relay.exe num PC ligado).
// O pacote do jogo viaja intacto dentro do wrapper; o relay so olha
// codigo da sala + sender + papel. HELLO payload: 1 byte papel
// (1 = host, 0 = convidado). DATA do host vai p/ todos os convidados;
// DATA de convidado vai so p/ o host (que retransmite como no LAN).
// ACK (relay -> cliente) payload: 1 byte = jogadores na sala.
//   0..3 magic "CLRL"  4 versao(2)  5 tipo  6..7 codigo u16 BE
//   8..11 sender id u32 BE  12..13 tamanho interno u16 BE  14.. interno
static const int RELAY_HEADER = 14;
static const int RELAY_MAX_PACKET = RELAY_HEADER + LAN_MAX_PACKET;
static const uint16_t RELAY_DEFAULT_PORT = 27961;
enum RelayMsgType {
    RELAY_MSG_HELLO = 1,
    RELAY_MSG_DATA = 2,
    RELAY_MSG_BYE = 3,
    RELAY_MSG_ACK = 4
};
static inline int relay_pack(uint8_t *buf, int cap, uint8_t type,
                             uint16_t code, uint32_t sender,
                             const uint8_t *inner, int inner_len) {
    if (!buf || inner_len < 0 || inner_len > LAN_MAX_PACKET) return 0;
    int total = RELAY_HEADER + inner_len;
    if (total > cap) return 0;
    buf[0] = 'C'; buf[1] = 'L'; buf[2] = 'R'; buf[3] = 'L';
    buf[4] = 2;
    buf[5] = type;
    buf[6] = (uint8_t)(code >> 8); buf[7] = (uint8_t)code;
    buf[8] = (uint8_t)(sender >> 24); buf[9] = (uint8_t)(sender >> 16);
    buf[10] = (uint8_t)(sender >> 8); buf[11] = (uint8_t)sender;
    buf[12] = (uint8_t)(inner_len >> 8); buf[13] = (uint8_t)inner_len;
    if (inner_len > 0) memcpy(buf + RELAY_HEADER, inner, (size_t)inner_len);
    return total;
}
static inline bool relay_unpack(const uint8_t *buf, int len, uint8_t &type,
                                uint16_t &code, uint32_t &sender,
                                const uint8_t *&inner, int &inner_len) {
    if (!buf || len < RELAY_HEADER || len > RELAY_MAX_PACKET) return false;
    if (buf[0] != 'C' || buf[1] != 'L' || buf[2] != 'R' || buf[3] != 'L')
        return false;
    if (buf[4] != 2) return false;
    type = buf[5];
    if (type < RELAY_MSG_HELLO || type > RELAY_MSG_ACK) return false;
    code = (uint16_t)(((uint16_t)buf[6] << 8) | buf[7]);
    sender = ((uint32_t)buf[8] << 24) | ((uint32_t)buf[9] << 16) |
             ((uint32_t)buf[10] << 8) | (uint32_t)buf[11];
    inner_len = (buf[12] << 8) | buf[13];
    if (RELAY_HEADER + inner_len != len) return false;
    inner = buf + RELAY_HEADER;
    return true;
}
// JOIN_CODE / PUNCH payload: codigo da sala u16 BE.
static const int LAN_CODE_PAYLOAD = 2;
static inline int lanp_pack_code(uint8_t *p, int cap, uint16_t code) {
    if (cap < LAN_CODE_PAYLOAD) return 0;
    lanp_put_u16(p, code);
    return LAN_CODE_PAYLOAD;
}
static inline bool lanp_unpack_code(const uint8_t *p, int len,
                                    uint16_t &code) {
    if (!p || len < LAN_CODE_PAYLOAD) return false;
    code = lanp_get_u16(p);
    return true;
}

#endif // LAN_PROTO_H
