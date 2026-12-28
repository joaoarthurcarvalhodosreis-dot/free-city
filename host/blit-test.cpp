// Blit equivalence: blit_to_window vs a naive per-pixel reference, for
// several window geometries (incl. the 640x480 kernel surface) and all
// resolution tiers, including the reused-letterbox-border second call.
// v3.9: QUALIDADE is always on, so the reference reads the pre-converted
// (contrast+sharpen) source g_fb_dst; the filter itself is checked by
// the v34 HOSTCHECK in main.cpp. This test pins geometry/plan/borders.
// v3.22: window smaller than the frame (kernel 640 < 854) downsamples
// box 2x2 into g_fb_dst at dw x dh, so the plan is identity there.
#define main title_main
#include "../src/main.cpp"
#undef main

#include <vector>

static int check(int ww, int wh, int pitch, int wx, int wy, int tier,
                 bool direta = false) {
    set_tier(tier);
    for (int y = 0; y < g_rh; y++)
        for (int x = 0; x < g_rw; x++)
            g_fb[y * FB_STRIDE + x] = hash2(x * 3 + tier, y * 7) & 0xFFFFFFu;
    // arena bump: cada check ganha endereco novo, nunca reusado
    // (bordered[] guarda ponteiros; endereco reusado casaria
    // por coincidencia. No console os 2 front buffers sao os
    // mesmos sempre, entao o reuso la e o comportamento certo)
    static std::vector<uint32_t> arena(64u << 20);
    static size_t arena_off = 0;
    size_t px_n = (size_t)pitch * (wh + wy + 32);
    uint32_t *px = arena.data() + arena_off;
    arena_off += px_n + 1024;
    for (size_t i = 0; i < px_n; i++) px[i] = 0xDEADBEEFu;
    xex_frame f;
    f.pixels = px; f.pitch = pitch;
    f.window_x = wx; f.window_y = wy;
    f.window_width = ww; f.window_height = wh;
    blit_to_window(f, g_fb, g_rw, g_rh, g_fx_level, direta);
    // second call reuses the letterbox borders
    blit_to_window(f, g_fb, g_rw, g_rh, g_fx_level, direta);
    float scale = fminf((float)ww / g_rw, (float)wh / g_rh);
    int dw = (int)(g_rw * scale), dh = (int)(g_rh * scale);
    int ox = (ww - dw) / 2, oy = (wh - dh) / 2;
    for (int y = 0; y < wh; y++) {
        for (int x = 0; x < ww; x++) {
            uint32_t want = xex_video_rgb(0, 0, 0);
            if (x >= ox && x < ox + dw && y >= oy && y < oy + dh) {
                if (ww == g_rw && wh == g_rh) { // v0.4.3 blit direto
                    uint32_t src = g_fb[y * FB_STRIDE + x];
                    auto cl = [](int v) {
                        int o = 128 + ((v - 128) * 53) / 50;
                        return (uint8_t)(o < 0 ? 0 : o > 255 ? 255 : o);
                    };
                    want = xex_video_rgb(cl((src >> 16) & 255),
                                         cl((src >> 8) & 255),
                                         cl(src & 255));
                } else if (dw < g_rw || dh < g_rh) // v3.22 downsample
                    want = g_fb_dst[(y - oy) * FB_STRIDE + (x - ox)];
                else
                    want = g_fb_dst[(y - oy) * g_rh / dh * FB_STRIDE +
                                    (x - ox) * g_rw / dw];
            }
            uint32_t got = px[xex_video_tiled_index(wx + x, wy + y, pitch)];
            if (got != want) {
                printf("BLITTEST FAIL %dx%d pitch=%d off=%d,%d tier=%d at %d,%d got=%08x want=%08x\n",
                       ww, wh, pitch, wx, wy, tier, x, y, got, want);
                return 1;
            }
        }
    }
    printf("BLITTEST OK %dx%d pitch=%d off=%d,%d tier=%d (%dx%d)%s\n",
           ww, wh, pitch, wx, wy, tier, g_rw, g_rh,
           direta ? " direta" : "");
    return 0;
}

int main() {
    int fails = 0;
    g_tier_cap = TIER_1280; // v3.23 opcoes ate 1280x720
    // kernel 640x480 com cada resolucao do menu (downsample)
    for (int i = 0; i < RES_OPT_N; i++)
        fails += check(640, 480, 640, 0, 0, RES_OPT_TIER[i]);
    fails += check(1920, 1080, 1920, 0, 0, TIER_854);
    fails += check(1280, 720, 1280, 0, 0, TIER_854);
    fails += check(1920, 1080, 1920, 0, 0, TIER_960);
    fails += check(1280, 720, 1280, 0, 0, TIER_1280);
    fails += check(800, 600, 832, 32, 32, TIER_960);
    fails += check(1366, 768, 1376, 0, 0, TIER_1024);
    fails += check(1024, 768, 1024, 0, 0, TIER_960);
    // v0.6.5 COPIA DIRETA: mesmas geometrias sem o plano,
    // incluindo voltar p/ o plano na mesma geometria
    for (int i = 0; i < RES_OPT_N; i++)
        fails += check(640, 480, 640, 0, 0, RES_OPT_TIER[i], true);
    fails += check(1920, 1080, 1920, 0, 0, TIER_928, true);
    fails += check(1920, 1080, 1920, 0, 0, TIER_928, false);
    fails += check(1920, 1080, 1920, 0, 0, TIER_1280, true);
    fails += check(1280, 720, 1280, 0, 0, TIER_928, true);
    fails += check(800, 600, 832, 32, 32, TIER_960, true);
    fails += check(1366, 768, 1376, 0, 0, TIER_1024, true);
    g_tier_cap = TIER_854;
    set_tier(TIER_854);
    printf("BLITTEST %s\n", fails ? "FAIL" : "ALL OK");
    return fails ? 1 : 0;
}
