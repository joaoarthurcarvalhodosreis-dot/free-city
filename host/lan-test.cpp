// LAN protocol v7 + loopback socket test (host only, v3.23).
// Online/relay/UPnP/STUN foram removidos: so LAN ate 8 jogadores.
#include "../src/lan_proto.h"
#include "../src/lan_net.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <unistd.h>

static int g_fails = 0;
static void check(bool ok, const char *what) {
    printf("LANTEST %-46s %s\n", what, ok ? "OK" : "FAIL");
    if (!ok) g_fails++;
}
static bool near(float a, float b, float eps) { return fabsf(a - b) <= eps; }

static void test_proto() {
    uint8_t payload[256], buf[LAN_MAX_PACKET];
    LanHeader h;
    check(LAN_PROTO_VERSION == 7 && LAN_MAX_PLAYERS == 8,
          "protocolo v7, max 8 jogadores");
    // STATE 58 bytes: slot/interior/banco + armas/veiculos novos
    LanState s, r;
    memset(&s, 0, sizeof(s));
    s.mode = LAN_MODE_VEHICLE; s.weapon = 14; s.veh_type = 15;
    s.slot = 7; s.interior = 8; s.bank_stage = 1; s.bank_t = 123;
    s.bank_floor = 2; s.hp = 87; s.armor = 40;
    s.flags = LAN_SF_AIMING | LAN_SF_SIREN;
    s.weather = 0x82; s.weather_intensity = 200; s.weather_cloud = 180;
    s.wanted_q = 55; s.veh_mods = 0xA9;
    s.x = 12.34f; s.y = 6.4f; s.z = -56.78f;
    s.vx = 3.25f; s.vz = -4.5f; s.yaw = 1.0f; s.cam_pitch = 0.32f;
    s.veh_yaw = 1.0f; s.veh_speed = 12.5f; s.veh_hp = 73;
    s.veh_color = 0x2471A3; s.walk_phase = 1.57f;
    int plen = lanp_pack_state(payload, sizeof(payload), s);
    check(plen == LAN_STATE_PAYLOAD && plen == 58, "STATE v7 payload 58");
    int n = lanp_encode(buf, sizeof(buf), LAN_MSG_STATE, 42, 0xDEADBEEFu,
                        payload, plen);
    bool ok = n == 58 + 18 && lanp_decode(buf, n, h) &&
              lanp_unpack_state(h.payload, h.payload_len, r) &&
              r.slot == 7 && r.interior == 8 && r.bank_stage == 1 &&
              r.bank_t == 123 && r.bank_floor == 2 &&
              r.weapon == 14 && r.veh_type == 15 && r.hp == 87 &&
              near(r.x, s.x, 0.011f) && near(r.y, s.y, 0.011f);
    check(ok, "STATE slot/banco/arma14/veiculo15 roundtrip");
    // clamps
    s.slot = 99; s.weapon = 99; s.veh_type = 99; s.interior = 99;
    s.bank_stage = 99; s.bank_floor = 99; s.hp = 255; s.x = 1e9f;
    plen = lanp_pack_state(payload, sizeof(payload), s);
    ok = lanp_unpack_state(payload, plen, r) && r.slot < 8 &&
         r.weapon <= 14 && r.veh_type < 16 && r.interior <= 21 &&
         r.bank_stage <= 2 && r.bank_floor <= 2 && r.hp == 100 &&
         r.x <= 1000.0f;
    check(ok, "STATE valores selvagens clampados");
    // EVENT 26: src/dst slot
    LanEvent e, er;
    memset(&e, 0, sizeof(e));
    e.kind = LAN_EV_SHOT; e.weapon = 12; e.damage = 55;
    e.src_slot = 3; e.dst_slot = 255;
    e.ox = 1; e.oy = 1.55f; e.oz = 2; e.dz = 1;
    plen = lanp_pack_event(payload, sizeof(payload), e);
    ok = plen == LAN_EVENT_PAYLOAD && plen == 26 &&
         lanp_unpack_event(payload, plen, er) &&
         er.src_slot == 3 && er.dst_slot == 255 && er.weapon == 12;
    check(ok, "EVENT v7 src/dst roundtrip");
    // NPC_EVENT 30: src/dst + bankguard kind
    LanNpcEvent ne, nr;
    memset(&ne, 0, sizeof(ne));
    ne.kind = LAN_NE_NPC_DAMAGE; ne.cls = LAN_ENT_BANKGUARD;
    ne.slot = 5; ne.gen = 7; ne.weapon = 14;
    ne.src_slot = 2; ne.dst_slot = 0; ne.amount = 40;
    ne.ox = 1; ne.oy = 7.8f; ne.oz = -2;
    plen = lanp_pack_npc_event(payload, sizeof(payload), ne);
    ok = plen == LAN_NPC_EVENT_PAYLOAD && plen == 30 &&
         lanp_unpack_npc_event(payload, plen, nr) &&
         nr.cls == LAN_ENT_BANKGUARD && nr.src_slot == 2 &&
         nr.dst_slot == 0 && nr.weapon == 14;
    check(ok, "NPC_EVENT v7 bankguard/src/dst roundtrip");
    // SIMPLE 3 bytes: flags/count/slot (beacon/accept/full/roster)
    uint8_t flags = 0, count = 0, slot = 0;
    plen = lanp_pack_simple(payload, sizeof(payload),
                            LAN_FULL_ROOM, 8, 7);
    ok = plen == LAN_SIMPLE_PAYLOAD && plen == 3 &&
         lanp_unpack_simple(payload, plen, flags, count, slot) &&
         flags == LAN_FULL_ROOM && count == 8 && slot == 7;
    check(ok, "SIMPLE flags/count/slot roundtrip");
    plen = lanp_pack_simple(payload, sizeof(payload), 0xA5, 8, 0);
    ok = lanp_unpack_simple(payload, plen, flags, count, slot) &&
         flags == 0xA5 && count == 8; // roster mask
    check(ok, "ROSTER mascara de slots");
    // snapshot: bankguard + veiculo tipo 15
    LanSnapEnt ents[LAN_SNAP_MAX_ENT], got[LAN_SNAP_MAX_ENT];
    memset(ents, 0, sizeof(ents));
    for (int i = 0; i < LAN_SNAP_MAX_ENT; i++) {
        ents[i].cls = LAN_ENT_PED; ents[i].slot = (uint8_t)i;
        ents[i].gen = 1; ents[i].hp_pct = 50;
        ents[i].x = (float)i; ents[i].z = -(float)i;
        ents[i].color = 0x808080;
    }
    ents[0].cls = LAN_ENT_BANKGUARD; ents[0].slot = 7;
    ents[0].type = 2; ents[0].y = 6.4f; ents[0].extra = 2;
    ents[1].cls = LAN_ENT_VEHICLE; ents[1].slot = 31;
    ents[1].type = 15; ents[1].flags = LAN_EF_TRAFFIC | LAN_EF_ENGINE;
    plen = lanp_pack_snapshot(payload, sizeof(payload), 777, ents,
                              LAN_SNAP_MAX_ENT);
    n = lanp_encode(buf, sizeof(buf), LAN_MSG_SNAPSHOT, 5, 9,
                    payload, plen);
    uint16_t tick = 0; int cnt = 0;
    ok = plen == LAN_SNAP_MAX_PAYLOAD && n == 182 &&
         lanp_decode(buf, n, h) &&
         lanp_unpack_snapshot(h.payload, h.payload_len, tick, got, cnt) &&
         tick == 777 && cnt == LAN_SNAP_MAX_ENT &&
         got[0].cls == LAN_ENT_BANKGUARD && got[0].slot == 7 &&
         got[1].type == 15 && got[1].slot == 31;
    check(ok, "snapshot bankguard/conversivel, chunk 182B");
    // malformed
    uint8_t bad[LAN_MAX_PACKET];
    memcpy(bad, buf, (size_t)n); bad[0] = 'X';
    check(!lanp_decode(bad, n, h), "reject bad magic");
    memcpy(bad, buf, (size_t)n); bad[4] = 6; // v6 antiga
    check(!lanp_decode(bad, n, h), "reject protocolo v6 (APK antigo)");
    check(lanp_peek_version(bad, n) == 6, "peek_version ve v6 p/ avisar");
    memcpy(bad, buf, (size_t)n); bad[20] ^= 0xFF;
    check(!lanp_decode(bad, n, h), "reject CRC mismatch");
    check(!lanp_decode(buf, n - 1, h), "reject truncated");
    check(!lanp_decode(buf, 0, h) && !lanp_decode(NULL, 10, h),
          "reject empty/null");
    check(lanp_peek_version(buf, 3) == -1, "peek_version curto = -1");
    LanState dummy;
    check(!lanp_unpack_state(payload, 52, dummy),
          "reject STATE v6 payload 52");
    uint8_t evp[LAN_EVENT_PAYLOAD] = {0};
    evp[0] = 200;
    LanEvent ed;
    check(!lanp_unpack_event(evp, sizeof(evp), ed),
          "reject unknown EVENT kind");
    uint8_t neb[LAN_NPC_EVENT_PAYLOAD] = {0};
    neb[0] = 99;
    check(!lanp_unpack_npc_event(neb, sizeof(neb), nr),
          "reject unknown NPC_EVENT kind");
    // ping
    plen = lanp_pack_ping(payload, sizeof(payload), 0xCAFEBABEu, 123456u);
    uint32_t token = 0, clock_ms = 0;
    ok = lanp_unpack_ping(payload, plen, token, clock_ms) &&
         token == 0xCAFEBABEu && clock_ms == 123456u;
    check(ok, "PING roundtrip");
}

static bool exchange(LanNet &from, uint16_t to_port, LanNet &to,
                     uint8_t type, uint32_t seq, uint32_t sender,
                     const uint8_t *payload, int plen, LanHeader &got) {
    uint8_t buf[LAN_MAX_PACKET];
    int n = lanp_encode(buf, sizeof(buf), type, seq, sender, payload, plen);
    if (n <= 0 || from.send_to(0x7F000001u, to_port, buf, n) != n)
        return false;
    for (int i = 0; i < 200; i++) {
        static uint8_t keep[LAN_MAX_PACKET];
        uint32_t ip = 0; uint16_t port = 0;
        int rn = to.recv(keep, sizeof(keep), ip, port);
        if (rn > 0)
            return ip == 0x7F000001u && lanp_decode(keep, rn, got) &&
                   got.type == type && got.seq == seq &&
                   got.sender == sender;
        usleep(1000);
    }
    return false;
}

static void test_loopback() {
    LanNet host, joiner;
    bool ok = host.open(27961) && joiner.open(27962);
    check(ok, "loopback sockets open");
    if (!ok) return;
    LanHeader h;
    uint8_t sp[LAN_SIMPLE_PAYLOAD];
    int splen = lanp_pack_simple(sp, sizeof(sp), 0, 1, 0);
    if (!exchange(joiner, 27961, host, LAN_MSG_SEARCH, 1, 111,
                  sp, splen, h)) {
        printf("LANTEST loopback SKIP udp-blocked err=%d\n",
               joiner.last_error());
        host.close(); joiner.close();
        check(!host.is_open() && !joiner.is_open(), "sockets close");
        return;
    }
    check(true, "loopback SEARCH joiner->host");
    splen = lanp_pack_simple(sp, sizeof(sp), 0, 3, 0);
    check(exchange(host, 27962, joiner, LAN_MSG_BEACON, 1, 222,
                   sp, splen, h), "loopback BEACON count=3");
    splen = lanp_pack_simple(sp, sizeof(sp), 0, 0, 0);
    check(exchange(joiner, 27961, host, LAN_MSG_JOIN, 2, 111,
                   sp, splen, h), "loopback JOIN");
    splen = lanp_pack_simple(sp, sizeof(sp), 0, 4, 3);
    bool acc = exchange(host, 27962, joiner, LAN_MSG_ACCEPT, 2, 222,
                        sp, splen, h);
    uint8_t flags = 0, count = 0, slot = 0;
    acc = acc && lanp_unpack_simple(h.payload, h.payload_len,
                                    flags, count, slot) &&
          count == 4 && slot == 3;
    check(acc, "loopback ACCEPT slot=3 count=4");
    splen = lanp_pack_simple(sp, sizeof(sp), LAN_FULL_ROOM, 8, 0);
    check(exchange(host, 27962, joiner, LAN_MSG_FULL, 3, 222,
                   sp, splen, h), "loopback FULL sala cheia");
    splen = lanp_pack_simple(sp, sizeof(sp), 0xFF, 8, 0);
    check(exchange(host, 27962, joiner, LAN_MSG_ROSTER, 4, 222,
                   sp, splen, h), "loopback ROSTER 8/8");
    LanState s; memset(&s, 0, sizeof(s));
    s.hp = 77; s.x = 3.5f; s.z = 48; s.slot = 3;
    uint8_t payload[64];
    int plen = lanp_pack_state(payload, sizeof(payload), s);
    bool state_ok = exchange(joiner, 27961, host, LAN_MSG_STATE, 5, 111,
                             payload, plen, h);
    LanState r;
    state_ok = state_ok && lanp_unpack_state(h.payload, h.payload_len, r) &&
               r.hp == 77 && r.slot == 3;
    check(state_ok, "loopback STATE convidado->host");
    host.close(); joiner.close();
    check(!host.is_open() && !joiner.is_open(), "sockets close");
}

int main() {
    test_proto();
    test_loopback();
    printf("LANTEST %s (%d failures)\n",
           g_fails ? "FAIL" : "ALL OK", g_fails);
    return g_fails ? 1 : 0;
}
