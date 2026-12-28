#define main title_main
#include "../src/main.cpp"
#undef main
int main() {
    gen_city();
    memset(&P, 0, sizeof(P));
    P.hp = 72; P.armor = 40; P.money = 1234; P.weapon = W_SMG; P.ammo[W_SMG] = 87; P.vehicle = -1;
    g_heat = 3.0f; g_fps_ema = 30.0f; g_work_ms_ema = 26.0f;
    g_cam_yaw = 0; g_cam_pitch = 0.32f;
    for (int tier = 0; tier < 4; tier++) {
        set_tier(tier);
        update_camera(0);
        draw_scene();
        draw_hud(false, 0);
        char hud[64];
        snprintf(hud, sizeof(hud), "/tmp/host-hud-tier%d.bmp", tier);
        dump_bmp(hud);
        draw_hud(true, 0);
        char path[64];
        snprintf(path, sizeof(path), "/tmp/host-controls-tier%d.bmp", tier);
        dump_bmp(path);
    }
    return 0;
}
