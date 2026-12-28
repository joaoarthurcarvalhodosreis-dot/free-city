// Host stubs for xexkit APIs: lets the title compile and run on a PC for
// syntax/logic/render checks. Scripted pad input walks, enters the starter
// car, drives, shoots and swaps weapons over 420 frames at a fixed 60 Hz.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <atomic>
#include "xex_video.h"
#include "xex_input.h"
#include "xex_audio.h"
#include "xex_runtime.h"

// tiled surface: height padded to a multiple of 32, like xexkit allocates.
// Window size defaults to the 640x480 kernel surface the title now asks
// for (xex_video_native=0); HOST_WIN=WxH overrides it for blit benchmarks.
static uint32_t g_pixels[1920 * 1088];
static int g_win_w = 0, g_win_h = 0;
static void win_size() {
    if (g_win_w) return;
    g_win_w = xex_video_force_width ? xex_video_force_width : 640;
    g_win_h = xex_video_force_height ? xex_video_force_height : 480;
    const char *e = getenv("HOST_WIN");
    if (e) {
        int w = 0, h = 0;
        if (sscanf(e, "%dx%d", &w, &h) == 2 && w >= 64 && w <= 1920 && h >= 64 && h <= 1080) {
            g_win_w = w; g_win_h = h;
        }
    }
}
// atomico: present roda na thread de copia (v0.6.2+),
// input le no principal; TSan limpo
static std::atomic<long> g_frame{0};
int xex_video_native = 1;
int xex_video_force_width = 0;
int xex_video_force_height = 0;
int xex_video_scaler_via_kernel = 0;
void (*xex_video_trace)(const char *, ...) = nullptr;

int xex_video_init(void) { return 0; }
const char *xex_video_error(void) { return "host stub"; }
xex_frame xex_video_begin(void) {
    xex_frame f;
    win_size();
    f.pixels = g_pixels; f.pitch = (g_win_w + 31) & ~31;
    f.window_x = 0; f.window_y = 0; f.window_width = g_win_w; f.window_height = g_win_h;
    return f;
}
void xex_video_present(void) { g_frame++; }
int xex_video_guide_visible(void) { return 0; }
void xex_video_shutdown(void) {}
void xex_video_dump_registers(const char *) {}
uint32_t xex_video_read_register(uint32_t) { return 0; }
void xex_video_write_register(uint32_t, uint32_t) {}
void xex_video_dump_lut(void) {}

int xex_input_get(int, xex_pad *pad) {
    memset(pad, 0, sizeof(*pad));
    long f = g_frame.load();
    if (f < 55) { pad->ly = 32767; }                       // walk forward
    else if (f == 60) { pad->buttons = XEX_PAD_Y; }        // Y tap: enter vehicle (v3.13)
    else if (f > 65 && f < 255) {                          // drive (RT only)
        pad->right_trigger = 230;
        if (f >= 245) pad->buttons = XEX_PAD_RB;            // RB drive-by
        if (f > 150 && f < 185) pad->lx = 20000;           // steer
        if (f > 225 && f < 242) pad->buttons = XEX_PAD_A;  // handbrake
    }
    else if (f >= 255 && f < 295) { pad->left_trigger = 255; } // brake to a stop
    else if (f == 300) { pad->buttons = XEX_PAD_Y; }       // Y tap: exit vehicle (v3.13)
    else if (f > 305 && f < 330) { pad->ly = 24000; pad->left_trigger = 200; } // aim-walk
    else if (f >= 330 && f < 365) { pad->left_trigger = 200; pad->right_trigger = 255; } // shoot
    else if (f == 370) { pad->buttons = XEX_PAD_Y; }       // swap weapon
    else if (f == 380) { pad->buttons = XEX_PAD_A; }       // run tap (v3.11)
    else if (f > 385) { pad->ly = 26000; pad->buttons = XEX_PAD_A; } // run (v3.11)
    if (f > 20 && f < 45) pad->rx = 9000;                  // look around a bit
    return 0;
}

static float g_audio_frame[XEX_AUDIO_CHANNELS * XEX_AUDIO_FRAME_SAMPLES];
static unsigned g_queued = 0;
int xex_audio_open(void) { return 0; }
unsigned xex_audio_queued(void) { unsigned q = g_queued; g_queued = 0; return q; }
float *xex_audio_next(void) { memset(g_audio_frame, 0, sizeof(g_audio_frame)); return g_audio_frame; }
void xex_audio_queue(void) { g_queued++; }
unsigned xex_audio_callbacks(void) {
    return (unsigned)g_frame.load();
}
unsigned xex_audio_underruns(void) { return 0; }
void xex_audio_close(void) {}

void xex_debug_write(const void *buf, size_t len) { fwrite(buf, 1, len, stderr); }
void xex_mount_devices(void) {}
int xex_mount(const char *, const char *) { return 0; }
int xex_unmount(const char *) { return 0; }
int xex_kernel_path(const char *path, char *out, size_t size) {
    snprintf(out, size, "%s", path); return 0;
}
void xex_notify(const char *text) { fprintf(stderr, "notify: %s\n", text); }
void xex_sleep_ms(unsigned) {}
uint64_t xex_timebase_freq(void) { return 49875000ull; }
uint64_t xex_timebase(void) {
    static std::atomic<uint64_t> t{0};
    return t.fetch_add(49875000ull / 60) + 49875000ull / 60;
}
