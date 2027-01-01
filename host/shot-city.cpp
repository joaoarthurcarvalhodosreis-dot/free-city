// Capturas da cidade no PC (v1.2.0): desenha cenas com as fachadas
// HD ligadas e desligadas, mede triangulos/pixels/tempo e confere
// que o desenho dividido em 2 nucleos sai igual ao de 1 nucleo.
// Uso: shot-city [pasta_de_saida]
//      shot-city --fuzz N   (N cameras aleatorias; use com ASan)
#define main title_main
#include "../src/main.cpp"
#undef main
#include <sys/stat.h>
#include <ctime>

struct Scene {
    const char *name;
    float x, z, y, yaw, pitch, hour;
};
static const Scene SCENES[] = {
    {"centro", 0.0f, 10.0f, 0.0f, 0.35f, 0.08f, 12.0f},
    {"esquina", 2.0f, 40.0f, 0.0f, 0.75f, 0.05f, 16.0f},
    {"leste", 192.0f, -20.0f, 0.0f, -0.45f, 0.06f, 10.0f},
    {"oeste", -192.0f, 30.0f, 0.0f, 0.60f, 0.10f, 9.0f},
    {"noite", 0.0f, 10.0f, 0.0f, 0.35f, 0.08f, 22.5f},
    {"porto", 0.0f, 300.0f, 0.0f, -0.60f, 0.10f, 18.3f},
    {"alto", 0.0f, -40.0f, 34.0f, 0.30f, 0.55f, 11.0f},
    {"perto", -2.0f, 4.0f, 0.0f, 1.45f, -0.05f, 13.0f},
};

static double now_ms() {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
static void place(const Scene &s) {
    memset(&P, 0, sizeof(P));
    P.hp = 100; P.vehicle = -1; P.heli = -1;
    P.x = s.x; P.z = s.z; P.y = s.y; P.yaw = s.yaw;
    g_cam_yaw = s.yaw; g_cam_pitch = s.pitch;
    g_clock_h = s.hour;
    daynight_apply();
    update_camera(0);
}

static float frand(float a, float b) {
    static uint32_t h = 12345;
    h ^= h << 13; h ^= h >> 17; h ^= h << 5;
    return a + (b - a) * (float)(h % 100000u) / 100000.0f;
}
static int fuzz(int frames) {
    for (int k = 0; k < frames; k++) {
        if (k % 25 == 0) set_tier((int)frand(0, 3.99f));
        bool split = (k / 10) % 2 == 1;
        split_set_enabled(split);
        g_sort_on = (k / 7) % 2 == 1;
        g_fac_want = k % 17 != 0;
        Scene s = {"fuzz", frand(-430, 430), frand(-430, 430),
                   k % 3 == 0 ? frand(0, 80) : 0.0f, frand(-3.2f, 3.2f),
                   frand(-0.5f, 1.2f), frand(0, 24)};
        if (k % 4 == 0 && true) { // colado num predio
            const Building &b = g_buildings[(int)frand(0, g_nbuildings - 1)];
            s.x = b.x + b.hx + frand(-0.6f, 0.6f);
            s.z = b.z + frand(-b.hz, b.hz);
        }
        place(s);
        draw_scene();
    }
    split_set_enabled(false);
    split_stop_thread();
    printf("fuzz: %d quadros OK\n", frames);
    return 0;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "/tmp/shots";
    mkdir(dir, 0755);
    gen_city();
    set_tier(2);
    facades_init();
    printf("res %dx%d facades_ok=%d\n", g_rw, g_rh, (int)g_fac_ok);
    if (argc > 2 && !strcmp(argv[1], "--fuzz")) return fuzz(atoi(argv[2]));
    int n = (int)(sizeof(SCENES) / sizeof(SCENES[0]));
    int fails = 0;
    static uint32_t ref[1280 * 720];
    for (int k = 0; k < n; k++) {
        const Scene &s = SCENES[k];
        for (int hd = 0; hd <= 1; hd++) {
            g_fac_want = hd != 0;
            place(s);
            draw_scene(); // aquece paletas e caches
            g_perf_tris = g_perf_px = 0;
            double t0 = now_ms();
            const int REP = 12;
            for (int r = 0; r < REP; r++) draw_scene();
            double ms = (now_ms() - t0) / REP;
            double b0 = now_ms(); // custo do blit como no jogo
            for (int r = 0; r < REP; r++)
                preconvert_source(true, !facades_on(), g_fb, g_rw, g_rh);
            double bms = (now_ms() - b0) / REP;
            printf("%-8s hd=%d  tris=%6ld  px=%8ld  %.2f ms  blit %.2f ms\n",
                   s.name, hd, g_perf_tris / REP, g_perf_px / REP, ms, bms);
            char path[256];
            snprintf(path, sizeof(path), "%s/%s_%s.bmp", dir, s.name,
                     hd ? "hd" : "antes");
            dump_bmp(path);
        }
        // 2 nucleos (lista gravada + faixas) = mesma imagem de 1
        for (int y = 0; y < g_rh; y++)
            memcpy(&ref[y * g_rw], &g_fb[y * FB_STRIDE], g_rw * 4);
        g_sort_on = false;
        if (split_set_enabled(true)) {
            draw_scene();
            long diff = 0;
            for (int y = 0; y < g_rh; y++)
                for (int x = 0; x < g_rw; x++)
                    diff += ref[y * g_rw + x] != g_fb[y * FB_STRIDE + x];
            printf("%-8s split difere em %ld px (flushes=%d max=%d)\n",
                   s.name, diff, g_cap_flushes, g_cap_max_n);
            if (diff) fails++;
            split_set_enabled(false);
        }
    }
    split_stop_thread();
    printf("shot-city: %s\n", fails ? "FAIL" : "OK");
    return fails ? 1 : 0;
}
