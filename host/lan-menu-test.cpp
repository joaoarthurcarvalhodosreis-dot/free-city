// LAN menu + LAN 8 state-machine test (host only, v3.23).
// Menu sem online, host + 7 convidados simulados por sockets
// loopback, 9o rejeitado, retransmissao STATE/EVENT, BYE,
// timeout, versao diferente, pacotes invalidos, avatar/dano.
#define main title_main
#include "../src/main.cpp"
#include <ctime>
#undef main

static int g_fails = 0;
static void check(bool ok, const char *what) {
    printf("LANMENU %-46s %s\n", what, ok ? "OK" : "FAIL");
    if (!ok) g_fails++;
}
static Input mk_input(uint16_t buttons) {
    Input in; memset(&in, 0, sizeof(in));
    in.pad.buttons = buttons;
    return in;
}
static void pump(int frames = 30) {
    for (int i = 0; i < frames; i++) {
        lan_frame_update(mk_input(0), 1.0f / 60);
        struct timespec ts = {0, 1000000};
        nanosleep(&ts, NULL);
    }
}
static int recv_type(LanNet &net, int want, LanHeader &out,
                     uint8_t *keep) {
    for (int i = 0; i < 200; i++) {
        uint32_t ip = 0; uint16_t port = 0;
        int n = net.recv(keep, LAN_MAX_PACKET, ip, port);
        if (n > 0) {
            LanHeader h;
            if (lanp_decode(keep, n, h) && h.type == want) {
                out = h;
                return n;
            }
        } else {
            struct timespec ts = {0, 1000000};
            nanosleep(&ts, NULL);
        }
    }
    return 0;
}
static void drain(LanNet &net) {
    uint8_t rb[LAN_MAX_PACKET]; uint32_t ip = 0; uint16_t port = 0;
    while (net.recv(rb, sizeof(rb), ip, port) > 0) {}
}
static void send_simple(LanNet &from, uint16_t to_port, uint8_t type,
                        uint32_t seq, uint32_t sender) {
    uint8_t payload[LAN_SIMPLE_PAYLOAD], pkt[LAN_MAX_PACKET];
    int plen = lanp_pack_simple(payload, sizeof(payload), 0, 0, 0);
    int n = lanp_encode(pkt, sizeof(pkt), type, seq, sender,
                        payload, plen);
    from.send_to(0x7F000001u, to_port, pkt, n);
}

int main() {
    gen_city();
    memset(&P, 0, sizeof(P));
    P.x = road_line(6) + 3.5f; P.z = road_line(6);
    P.hp = 100; P.money = 250; P.vehicle = -1; P.heli = -1;
    P.ammo[W_PISTOL] = 60; P.owned[W_PISTOL] = true;
    init_helis();
    g_cam_yaw = 0; g_cam_pitch = 0.32f;
    vertical_init();

    // menu 5 itens: solo/LAN/sem portas/normal/mudancas
    g_lan_mode = LUI_MENU; g_lan_sel = 0;
    check(lan_ensure_socket(), "menu socket opens");
    set_tier(TIER_854);
    update_camera(0); draw_scene(); lan_draw_menu();
    dump_bmp("host-v323-lan-menu.bmp");
    lan_frame_update(mk_input(XEX_PAD_DOWN), 1.0f / 60);
    check(g_lan_sel == 1, "down = MULTIPLAYER");
    lan_frame_update(mk_input(XEX_PAD_DOWN), 1.0f / 60);
    check(g_lan_sel == 2, "down x2 = NOVIDADES");
    lan_frame_update(mk_input(XEX_PAD_DOWN), 1.0f / 60);
    check(g_lan_sel == 3, "down x3 = PROCURAR ATUALIZACAO");
    lan_frame_update(mk_input(XEX_PAD_DOWN), 1.0f / 60);
    check(g_lan_sel == 4, "down x4 = CREDITOS");
    lan_frame_update(mk_input(XEX_PAD_DOWN), 1.0f / 60);
    check(g_lan_sel == 0, "menu wrap 5 itens");
    // join search timeout (MULTIPLAYER > LAN > entrar)
    g_lan_sel = 1;
    lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
    check(g_lan_mode == LUI_MULTIPLAYER, "submenu MULTIPLAYER abre");
    g_mp_sel = 0;
    lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
    check(g_lan_mode == LUI_SUBMENU && g_sub_kind == 0,
          "submenu LAN abre");
    g_sub_sel = 1;
    lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
    check(g_lan_mode == LUI_JOIN_SEARCH, "ENTRAR NA SALA LAN busca");
    for (int i = 0; i < 120 && g_lan_mode == LUI_JOIN_SEARCH; i++)
        lan_frame_update(mk_input(0), 0.1f);
    check(g_lan_mode == LUI_JOIN_FAILED &&
          strstr(g_lan_status, "NENHUMA SALA") != NULL,
          "busca timeout com mensagem");
    lan_frame_update(mk_input(XEX_PAD_B), 1.0f / 60);
    check(g_lan_mode == LUI_MENU, "B volta ao menu");
    // host cria sala e ja joga (MULTIPLAYER > LAN > criar)
    g_lan_sel = 1;
    lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
    g_mp_sel = 0;
    lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
    g_sub_sel = 0;
    bool started = lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
    check(started && g_lan_mode == LUI_HOST_WAIT && g_lan_is_host &&
          g_lan_count == 1 && g_my_slot == 0,
          "host cria sala LAN 1/8 e joga ja");
    uint16_t host_port = g_lan_net.diag().bound_port;
    // 7 convidados entram (slots 1..7)
    LanNet guests[7];
    bool join_ok = true;
    for (int i = 0; i < 7; i++) {
        if (!guests[i].open((uint16_t)(28001 + i))) join_ok = false;
        send_simple(guests[i], host_port, LAN_MSG_JOIN, 1,
                    9000 + (uint32_t)i);
        pump(10);
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        if (!recv_type(guests[i], LAN_MSG_ACCEPT, h, keep))
            join_ok = false;
        else {
            uint8_t fl = 0, cnt = 0, slot = 0;
            lanp_unpack_simple(h.payload, h.payload_len, fl, cnt, slot);
            if (slot != i + 1 || cnt != i + 2) join_ok = false;
        }
        drain(guests[i]);
    }
    check(join_ok && g_lan_count == 8 &&
          g_lan_mode == LUI_CONNECTED,
          "7 convidados entram, LAN 8/8");
    // 9o jogador rejeitado FULL
    LanNet ninth; ninth.open(28009);
    send_simple(ninth, host_port, LAN_MSG_JOIN, 1, 9999);
    pump(10);
    {
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool full = recv_type(ninth, LAN_MSG_FULL, h, keep) > 0;
        uint8_t fl = 0, cnt = 0, slot = 0;
        if (full)
            lanp_unpack_simple(h.payload, h.payload_len, fl, cnt, slot);
        check(full && (fl & LAN_FULL_ROOM) && cnt == 8 &&
              g_lan_count == 8, "9o jogador FULL sala cheia");
    }
    ninth.close();
    // re-JOIN de quem ja esta: re-ACCEPT mesmo slot
    g_lan_clock += 0.3f;
    send_simple(guests[2], host_port, LAN_MSG_JOIN, 2, 9002);
    pump(10);
    {
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool re = recv_type(guests[2], LAN_MSG_ACCEPT, h, keep) > 0;
        uint8_t fl = 0, cnt = 0, slot = 0;
        if (re)
            lanp_unpack_simple(h.payload, h.payload_len, fl, cnt, slot);
        check(re && slot == 3 && g_lan_count == 8,
              "re-JOIN re-ACCEPT slot 3");
    }
    // STATE do convidado slot1 retransmitido ao slot2
    for (int i = 0; i < 7; i++) drain(guests[i]);
    {
        LanState st; memset(&st, 0, sizeof(st));
        st.slot = 1; st.hp = 66; st.x = P.x + 4; st.z = P.z + 9;
        st.weapon = W_PISTOL;
        uint8_t sp[LAN_STATE_PAYLOAD], pkt[LAN_MAX_PACKET];
        int splen = lanp_pack_state(sp, sizeof(sp), st);
        int n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_STATE, 10,
                            9000, sp, splen);
        guests[0].send_to(0x7F000001u, host_port, pkt, n);
        pump(10);
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool relay = recv_type(guests[1], LAN_MSG_STATE, h, keep) > 0;
        LanState r;
        relay = relay && lanp_unpack_state(h.payload, h.payload_len, r) &&
                r.slot == 1 && r.hp == 66;
        check(relay && g_peers[1].have_cur,
              "host retransmite STATE P2 -> P3");
        // STATE forjado: slot2 mandando como slot1 e ignorado
        st.slot = 1; st.hp = 11;
        splen = lanp_pack_state(sp, sizeof(sp), st);
        n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_STATE, 11,
                        9001, sp, splen);
        guests[1].send_to(0x7F000001u, host_port, pkt, n);
        pump(10);
        check(g_peers[1].cur.hp == 66,
              "STATE forjado de outro slot ignorado");
    }
    // EVENT PvP retransmitido + dano receiver-authoritative
    for (int i = 0; i < 7; i++) drain(guests[i]);
    {
        LanEvent e; memset(&e, 0, sizeof(e));
        e.kind = LAN_EV_SHOT; e.weapon = W_PISTOL; e.damage = 26;
        e.src_slot = 1; e.dst_slot = 255;
        e.ox = P.x; e.oy = 1.55f; e.oz = P.z - 10; e.dz = 1;
        uint8_t ep[LAN_EVENT_PAYLOAD], pkt[LAN_MAX_PACKET];
        int eplen = lanp_pack_event(ep, sizeof(ep), e);
        int n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_EVENT, 20,
                            9000, ep, eplen);
        P.hp = 100; P.armor = 0; P.vehicle = -1; P.heli = -1;
        guests[0].send_to(0x7F000001u, host_port, pkt, n);
        pump(10);
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool relay = recv_type(guests[2], LAN_MSG_EVENT, h, keep) > 0;
        check(relay && P.hp > 73 && P.hp < 75,
              "EVENT retransmitido + dano no host");
    }
    // pacote invalido + versao antiga: ignorados, aviso de versao
    {
        uint8_t junk[32] = {0};
        guests[0].send_to(0x7F000001u, host_port, junk, sizeof(junk));
        uint8_t sp[LAN_SIMPLE_PAYLOAD], pkt[LAN_MAX_PACKET];
        int splen = lanp_pack_simple(sp, sizeof(sp), 0, 0, 0);
        int n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_JOIN, 1,
                            424242, sp, splen);
        pkt[4] = 6; // protocolo v6 (APK antigo)
        guests[0].send_to(0x7F000001u, host_port, pkt, n);
        pump(10);
        check(g_lan_count == 8 && g_lan_version_seen &&
              strstr(g_lan_status, "VERSAO DIFERENTE") != NULL,
              "lixo ignorado, v6 avisa versao diferente");
    }
    // BYE de convidado: sai, roster, contagem cai
    for (int i = 0; i < 7; i++) drain(guests[i]);
    send_simple(guests[6], host_port, LAN_MSG_BYE, 30, 9006);
    pump(10);
    {
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool roster = recv_type(guests[0], LAN_MSG_ROSTER, h, keep) > 0;
        uint8_t fl = 0, cnt = 0, slot = 0;
        if (roster)
            lanp_unpack_simple(h.payload, h.payload_len, fl, cnt, slot);
        check(g_lan_count == 7 && roster && cnt == 7 &&
              !(fl & (1u << 7)), "BYE P8 sai, roster 7/8");
    }
    // timeout: slot6 sem sinal > 3 s sai (outros renovados)
    for (int k = 1; k <= 6; k++) g_peers[k].last_rx = g_lan_clock;
    g_peers[6].last_rx = g_lan_clock - 4.0f;
    lan_frame_update(mk_input(0), 1.0f / 60);
    check(g_lan_count == 6 && !g_peers[6].active,
          "timeout convidado sem sinal sai");
    // avatar/raycast do peer foco
    {
        LanState st; memset(&st, 0, sizeof(st));
        st.slot = 1; st.hp = 80; st.weapon = W_PISTOL;
        st.x = P.x; st.z = P.z + 12; st.yaw = (float)M_PI;
        g_peers[1].cur = st;
        g_peers[1].t_cur = g_lan_clock;
        g_peers[1].have_cur = true;
        g_peers[1].have_prev = false;
        g_peers[1].last_rx = g_lan_clock;
        lan_update_remote_render();
        update_camera(0); draw_scene(); draw_hud(false, 0);
        dump_bmp("host-v323-lan-peer.bmp");
        RayHit hit = raycast_world(V3(P.x, 1.55f, P.z),
                                   V3(0, 0, 1), 160.0f, 0.3f);
        check(g_remote_active && hit.remote == 1 &&
              hit.t > 10 && hit.t < 14,
              "avatar remoto + raycast capsula");
    }
    // voltar ao inicio encerra sessao (BYE a todos)
    for (int i = 0; i < 7; i++) drain(guests[i]);
    return_to_title();
    pump(5);
    {
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool bye = recv_type(guests[0], LAN_MSG_BYE, h, keep) > 0;
        check(bye && g_lan_mode == LUI_MENU,
              "VOLTAR AO INICIO manda BYE, menu LAN");
    }
    for (int i = 0; i < 7; i++) guests[i].close();
    // convidado: host encerra -> volta ao menu; timeout idem
    {
        LanNet host2; host2.open(28020);
        g_lan_mode = LUI_MENU; g_lan_sel = 1;
        lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
        g_mp_sel = 0;
        lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
        g_sub_sel = 1;
        lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
        // beacon do host2
        uint8_t sp[LAN_SIMPLE_PAYLOAD], pkt[LAN_MAX_PACKET];
        int splen = lanp_pack_simple(sp, sizeof(sp), 0, 2, 8);
        int n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_BEACON, 1,
                            555001, sp, splen);
        host2.send_to(0x7F000001u, g_lan_net.diag().bound_port, pkt, n);
        pump(10);
        // host2 recebe JOIN e aceita slot 4
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool join_rx = recv_type(host2, LAN_MSG_JOIN, h, keep) > 0;
        splen = lanp_pack_simple(sp, sizeof(sp), 0, 5, 4);
        n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_ACCEPT, 2,
                        555001, sp, splen);
        host2.send_to(0x7F000001u, g_lan_net.diag().bound_port, pkt, n);
        pump(10);
        check(join_rx && g_lan_mode == LUI_CONNECTED &&
              g_my_slot == 4 && g_lan_count == 5,
              "convidado entra slot 4, LAN 5/8");
        // roster com P2/P3/P6
        splen = lanp_pack_simple(sp, sizeof(sp),
                                 (uint8_t)((1u << 0) | (1u << 1) |
                                           (1u << 2) | (1u << 4) |
                                           (1u << 5)),
                                 5, 0);
        n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_ROSTER, 3,
                        555001, sp, splen);
        host2.send_to(0x7F000001u, g_lan_net.diag().bound_port, pkt, n);
        pump(10);
        check(g_peers[1].active && g_peers[2].active &&
              g_peers[5].active && !g_peers[3].active,
              "roster ativa peers remotos");
        // host BYE -> menu
        send_simple(host2, g_lan_net.diag().bound_port,
                    LAN_MSG_BYE, 4, 555001);
        pump(10);
        check(g_lan_mode == LUI_MENU &&
              strstr(g_lan_status, "HOST ENCERROU") != NULL,
              "host encerra, convidado volta ao menu");
        host2.close();
    }
    // v0.6.0 online: host direto exige codigo; errado = FULL,
    // certo = ACCEPT; PUNCH responde; relay wrapper ida/volta
    {
        lan_ensure_socket();
        lan_start_host_kind(NK_DIRECT);
        g_lan_room_code = 4242;
        uint16_t hp = g_lan_net.diag().bound_port;
        LanNet guest; guest.open(28030);
        uint8_t cp[LAN_CODE_PAYLOAD], pkt[LAN_MAX_PACKET];
        int clen = lanp_pack_code(cp, sizeof(cp), 1111);
        int n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_JOIN_CODE, 1,
                            777001, cp, clen);
        guest.send_to(0x7F000001u, hp, pkt, n);
        pump(10);
        LanHeader h; static uint8_t keep[LAN_MAX_PACKET];
        bool full = recv_type(guest, LAN_MSG_FULL, h, keep) > 0;
        uint8_t fl = 0, cnt = 0, sl = 0;
        lanp_unpack_simple(h.payload, h.payload_len, fl, cnt, sl);
        check(full && (fl & LAN_FULL_BAD_CODE) && g_lan_count == 1,
              "online codigo errado rejeitado");
        clen = lanp_pack_code(cp, sizeof(cp), 4242);
        n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_PUNCH, 2,
                        777001, cp, clen);
        guest.send_to(0x7F000001u, hp, pkt, n);
        pump(10);
        check(recv_type(guest, LAN_MSG_PUNCH, h, keep) > 0,
              "hole punch probe respondido");
        n = lanp_encode(pkt, sizeof(pkt), LAN_MSG_JOIN_CODE, 3,
                        777001, cp, clen);
        guest.send_to(0x7F000001u, hp, pkt, n);
        pump(10);
        bool acc = recv_type(guest, LAN_MSG_ACCEPT, h, keep) > 0;
        lanp_unpack_simple(h.payload, h.payload_len, fl, cnt, sl);
        check(acc && sl == 1 && g_lan_count == 2 &&
              g_lan_mode == LUI_CONNECTED,
              "online codigo certo entra slot 1");
        // relay wrapper
        uint8_t wrapped[RELAY_MAX_PACKET];
        int wn = relay_pack(wrapped, sizeof(wrapped), RELAY_MSG_DATA,
                            4242, 777001, pkt, n);
        uint8_t rt; uint16_t rc; uint32_t rs;
        const uint8_t *inner; int ilen;
        check(wn > 0 && relay_unpack(wrapped, wn, rt, rc, rs,
                                     inner, ilen) &&
              rc == 4242 && ilen == n &&
              memcmp(inner, pkt, (size_t)n) == 0,
              "relay wrapper v2 ida/volta");
        guest.close();
        lan_back_to_menu();
    }
    // solo continua funcionando
    g_lan_mode = LUI_MENU; g_lan_sel = 0;
    bool solo = lan_frame_update(mk_input(XEX_PAD_A), 1.0f / 60);
    check(solo && g_lan_mode == LUI_OFF && !g_lan_net.is_open(),
          "solo inicia, socket fechado");
    lan_shutdown();
    printf("LANMENU %s (%d failures)\n",
           g_fails ? "FAIL" : "ALL OK", g_fails);
    return g_fails ? 1 : 0;
}
