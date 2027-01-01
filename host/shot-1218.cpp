// Foto host v1.2.18: motos novas em fila, carro esterçando,
// jetski, e checks de colisao NPC-carro / estacionado / pier.
#define main title_main
#include "../src/main.cpp"
#undef main
#include <sys/stat.h>
int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "/tmp/shots-1218";
    mkdir(dir, 0755);
    gen_city(); set_tier(2); facades_init(); spawn_initial_world();
    // checks
    memset(g_vehicles, 0, sizeof(g_vehicles));
    float x = 0, z = 0;
    int vi = spawn_vehicle(0, 0, 0, VT_SEDAN, false);
    x = 0.2f; z = 0.5f;
    bool hit = collide_buildings(x, z, 0.45f, 0);
    printf("vi=%d ativo=%d x=%.1f z=%.1f\n", vi, vi>=0?g_vehicles[vi].active:0, vi>=0?g_vehicles[vi].x:0, vi>=0?g_vehicles[vi].z:0); printf("CHECK npc-carro hit=%d empurrado x=%.2f z=%.2f\n", hit, x, z);
    printf("CHECK pier na rua=%d na areia=%d\n",
           on_pier(CITY_HALF - 4, PIER_EAST_Z),
           on_pier(CITY_HALF + 20, PIER_EAST_Z));
    int bad_park = 0, park = 0;
    for (int i = 0; i < g_nprops; i++) {
        const Prop &p = g_props[i];
        if (p.kind != 6) continue;
        park++;
        // estacionado de rua: distancia ao centro da via mais perto
        float lx = fabsf(p.x - roundf(p.x / PITCH) * PITCH);
        float lz = fabsf(p.z - roundf(p.z / PITCH) * PITCH);
        float off = fminf(lx, lz);
        if (off < 5.0f && off > 0.5f && fabsf(p.x) < CITY_HALF &&
            fabsf(p.z) < CITY_HALF && p.hx < 3 && p.hz < 3) {
            // dentro de quarteirao (estacionamento) tem off grande;
            // so conta se estiver na faixa da rua (off 3..5)
            if (off > 3.0f) bad_park++;
        }
    }
    printf("CHECK estacionados=%d na faixa=%d\n", park, bad_park);
    // cena: fila de motos + carro
    memset(g_peds, 0, sizeof(g_peds));
    memset(g_vehicles, 0, sizeof(g_vehicles));
    P.x = 0; P.z = -4.0f; P.y = 0; P.yaw = 0; P.vehicle = -1; P.heli = -1;
    g_clock_h = 12.0f; daynight_apply();
    const int types[5] = {VT_MOTO, VT_CHOPPER, VT_MOTO_SPORT,
                          VT_MOBILETE, VT_SEDAN};
    const uint32_t cols[5] = {0xC0392B, 0x2C3E50, 0x27AE60,
                              0xF39C12, 0x2471A3};
    for (int i = 0; i < 5; i++) {
        int idx = spawn_vehicle(-7.2f + i * 3.6f, 2.0f, 0.5f,
                                types[i], true, cols[i]);
        if (idx >= 0) {
            g_vehicles[idx].engine_on = true;
            g_vehicles[idx].steer = 0.8f;
            g_vehicles[idx].wheel_spin = 0.7f + i;
            g_vehicles[idx].speed = 6.0f;
            if (i == 2) { // esportiva empinando c/ piloto junto
                g_vehicles[idx].wheelie = 0.55f;
                g_vehicles[idx].pitch = -0.55f;
            }
        }
    }
    int ji = spawn_vehicle(9.5f, 2.0f, 0.5f, VT_JETSKI, true, 0xFF7043);
    if (ji >= 0) { g_vehicles[ji].engine_on = true; g_vehicles[ji].speed = 5; }
    g_cam_yaw = 0.0f; g_cam_pitch = 0.18f;
    update_camera(0);
    draw_scene();
    char path[256];
    snprintf(path, sizeof(path), "%s/motos-1218.bmp", dir);
    dump_bmp(path);
    printf("shot-1218 OK -> %s\n", dir);
    return 0;
}
