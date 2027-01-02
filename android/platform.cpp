// Free City (antes Cidade Livre) -- Android platform layer (NativeActivity + ajudante Java minimo
// p/ atualizacao pelo GitHub na v1.1.0,
// no android_native_app_glue: the ANativeActivity callbacks, looper/input
// queue handling and lifecycle below are implemented directly here).
//
// Threading:
//   - main (UI) thread: ANativeActivity callbacks only; never blocks long.
//   - game thread: runs the engine's main(); returning exits the app.
//   - input thread: owns an ALooper, drains the AInputQueue into the
//     touch/gamepad state that xex_input_get(0) reads.
//   - AAudio callback thread: consumes the xex_audio ring (stereo mix).
//
// Video: xex_video_begin() locks the RGBA_8888 window surface and hands
// the engine a LINEAR frame (pitch == window_width, window at 0,0; see
// include/xex_video.h). If the surface stride/format does not allow a
// direct linear frame, an intermediate buffer is used and copied (with
// swizzle if BGRA) in xex_video_present(), which also draws the touch
// overlay after the engine's blit. While paused/windowless, begin()
// sleeps (no busy-spin) and returns a dummy frame; present() is a no-op.
// On destroy, BACK+START is synthesized so the engine's own exit path
// (hold Back+Start) ends main() cleanly.
//
// Touch layout (landscape, u = min(width,height)):
//   bottom-left : dynamic-origin virtual joystick -> lx/ly
//   right drag  : camera -> rx/ry (velocity, decays)
//   bottom-right: ATIRAR/ACELERAR (RT), MIRAR/FREIO (LT),
//                 PULAR/NITRO/FOGUETE (B), ENTRAR/SAIR (Y),
//                 CORRER/FREIO/EMPINAR (A), ARMAS roda (LB segurar +
//                 arrastar p/ escolher), ABAIXAR/BUZINA (clique esq),
//                 GUARDAR/SACAR (v3.4 holster, queued tap channel)
//   top-right   : PAUSA (Start), MAPA (Back tap=map, hold=FPS)
//   top-left    : menu cluster ^ (D-pad up), v (down), OK (A), VOLTAR (B)
//   IP entry    : numeric keypad (engine sets cl_touch_keypad) replaces
//                 the action cluster; keys queue for cl_touch_key_pop()
// A physical gamepad/keyboard is merged into port 0 as a bonus.

#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/input.h>
#include <android/looper.h>
#include <sys/stat.h> // v1.2.27 pasta musicas
#include <android/log.h>
#include <android/window.h>
#include <aaudio/AAudio.h>
#include <jni.h>

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

#include "xex_video.h"
#include "xex_input.h"
#include "xex_audio.h"
#include "xex_runtime.h"

#define LOG_TAG "FreeCity"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

extern int main(int argc, char **argv);

// ------------------------------------------------------------------ state
static struct App {
    std::mutex m;
    ANativeActivity *activity = nullptr;
    ANativeWindow *window = nullptr;
    AInputQueue *queue = nullptr;
    ALooper *input_looper = nullptr;
    bool resumed = false;
    bool focused = false;
    bool destroy_requested = false;
    bool game_started = false;
    std::atomic<bool> game_done{false};
    int win_w = 0, win_h = 0; // last known surface size
} g_app;

static uint64_t now_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
static void sleep_ms(unsigned ms) {
    struct timespec ts{(time_t)(ms / 1000), (long)(ms % 1000) * 1000000L};
    while (nanosleep(&ts, &ts) != 0) { /* retry on EINTR */ }
}

// ------------------------------------------------------------- touch UI
struct Btn {
    const char *label;
    float cx, cy, r;
    uint16_t bits;   // XEX_PAD_* set while held (0 if trigger-only)
    int trigger;     // 0 none, 1 = LT, 2 = RT
    int action;      // 0 none, 1 = holster toggle (queued tap)
    int cr, cg, cb;  // v1.0 Xbox colours (ABXY)
    float wide;      // ellipse x-radius factor (triggers/shoulders)
    uint8_t modes;   // 1 << modo em que o botao aparece
};
static const int MAX_BTNS = 48;
static Btn g_btns[MAX_BTNS];
static int g_nbtns = 0;
static int g_layout_w = 0, g_layout_h = 0;
static float g_rstick_cx = 0, g_rstick_cy = 0, g_rstick_r = 0; // v1.0

// Recompute button geometry for a surface size. Caller holds g_input_m.
static void layout_locked(int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (w == g_layout_w && h == g_layout_h && g_nbtns > 0) return;
    g_layout_w = w; g_layout_h = h;
    float u = (float)(w < h ? w : h);
    float W = (float)w, H = (float)h;
    int n = 0;
    // mobile: cada modo mostra so os seus botoes, com o nome da acao.
    // bits: 1 a pe, 2 carro, 4 heli, 8 moto, 16 menu/mapa
    const int FOOT = 1, CAR = 2 | 8, HELI = 4, MENU = 16, PLAY = 15;
    const int DARK = 0x1E1E28, RED = 0xD72D2D, GRN = 0x2E9632,
              BLU = 0x2D6EDC, YEL = 0xB4880F;
    // x,y,r em fracoes de u; negativo = medido da direita / de baixo
    auto add = [&](int modes, const char *label, float fx, float fy, float r,
                   uint16_t bits, int trigger = 0, int rgb = 0x1E1E28,
                   float wide = 1.0f, int action = 0) {
        if (n >= MAX_BTNS) return;
        g_btns[n++] = Btn{label, fx >= 0 ? fx * u : W + fx * u,
                          fy >= 0 ? fy * u : H + fy * u, r * u, bits, trigger,
                          action, rgb >> 16, (rgb >> 8) & 255, rgb & 255,
                          wide, (uint8_t)modes};
    };
    float mid = W * 0.5f / u;
    add(PLAY | MENU, "MAPA", mid - 0.12f, 0.07f, 0.042f, XEX_PAD_BACK, 0, DARK, 1.6f);
    add(PLAY | MENU, "PAUSA", mid + 0.12f, 0.07f, 0.042f, XEX_PAD_START, 0, DARK, 1.6f);
    add(PLAY, "CEL/CIMA", -0.17f, 0.40f, 0.036f, XEX_PAD_UP, 0, DARK, 1.9f); // sob o minimapa
    add(PLAY, "BAIXO", -0.17f, 0.51f, 0.036f, XEX_PAD_DOWN, 0, DARK, 1.9f);
    // a pe
    add(FOOT, "ATIRAR", -0.17f, -0.25f, 0.100f, 0, 2, RED);
    add(FOOT, "MIRAR", 0.12f, -0.45f, 0.070f, 0, 1); // esquerda, sob ARMAS (Arthur v1.2.23)
    add(FOOT, "PULAR", -0.37f, -0.37f, 0.065f, XEX_PAD_X, 0, BLU);
    add(FOOT, "CORRER", -0.17f, -0.47f, 0.065f, XEX_PAD_A, 0, GRN);
    add(FOOT, "ENTRAR", -0.39f, -0.57f, 0.065f, XEX_PAD_Y, 0, YEL);
    add(FOOT, "USAR", -0.58f, -0.15f, 0.060f, XEX_PAD_RB);
    add(FOOT, "BAIXAR", -0.58f, -0.32f, 0.052f, XEX_PAD_LTHUMB);
    add(FOOT, "GUARDAR", mid, -0.07f, 0.042f, 0, 0, DARK, 1.9f, 1);
    add(FOOT | CAR, "ARMAS", 0.12f, -0.65f, 0.060f, XEX_PAD_LB); // esquerda (Arthur)
    // carro, moto e barco (joystick so vira)
    add(CAR, "ACELERAR", -0.17f, -0.25f, 0.110f, 0, 2, GRN);
    add(CAR, "FREIO/RE", -0.43f, -0.18f, 0.085f, 0, 1, RED);
    add(CAR, "FREIO MAO", -0.17f, -0.48f, 0.065f, XEX_PAD_A); // acima do acelerador
    add(CAR, "NITRO", -0.39f, -0.41f, 0.065f, XEX_PAD_B, 0, BLU);
    add(CAR, "SAIR", -0.39f, -0.61f, 0.060f, XEX_PAD_Y, 0, YEL);
    add(CAR, "TIRO/USAR", -0.63f, -0.32f, 0.065f, XEX_PAD_RB);
    add(CAR, "BUZINA", -0.66f, -0.13f, 0.050f, XEX_PAD_LTHUMB);
    add(CAR | HELI, "RADIO", -0.66f, -0.52f, 0.050f, XEX_PAD_RIGHT); // v1.2.27 troca musica
    // helicoptero
    add(HELI, "SOBE", -0.17f, -0.25f, 0.100f, 0, 2, GRN);
    add(HELI, "DESCE", -0.41f, -0.17f, 0.075f, 0, 1);
    add(HELI, "TIRO", -0.37f, -0.39f, 0.065f, XEX_PAD_RB, 0, RED);
    add(HELI, "FOGUETE", -0.17f, -0.47f, 0.065f, XEX_PAD_B, 0, RED);
    add(HELI, "SAIR", -0.39f, -0.61f, 0.060f, XEX_PAD_Y, 0, YEL);
    // menus, pausa e mapa
    add(MENU, "^", 0.30f, -0.41f, 0.062f, XEX_PAD_UP);
    add(MENU, "v", 0.30f, -0.15f, 0.062f, XEX_PAD_DOWN);
    add(MENU, "ESQ", 0.17f, -0.28f, 0.062f, XEX_PAD_LEFT);
    add(MENU, "DIR", 0.43f, -0.28f, 0.062f, XEX_PAD_RIGHT);
    add(MENU, "A OK", -0.17f, -0.25f, 0.090f, XEX_PAD_A, 0, GRN);
    add(MENU, "B VOLTAR", -0.40f, -0.18f, 0.070f, XEX_PAD_B, 0, RED);
    add(MENU, "X", -0.38f, -0.40f, 0.055f, XEX_PAD_X, 0, BLU);
    add(MENU, "Y", -0.17f, -0.47f, 0.055f, XEX_PAD_Y, 0, YEL);
    add(MENU, "LT", 0.13f, 0.08f, 0.045f, 0, 1, DARK, 1.6f);
    add(MENU, "LB", 0.13f, 0.19f, 0.045f, XEX_PAD_LB, 0, DARK, 1.6f);
    add(MENU, "RT", -0.13f, 0.08f, 0.045f, 0, 2, DARK, 1.6f);
    add(MENU, "RB", -0.13f, 0.19f, 0.045f, XEX_PAD_RB, 0, DARK, 1.6f);
    g_rstick_r = 0; // camera = arrastar o lado direito
    g_nbtns = n;
}

enum TouchRole { ROLE_NONE = 0, ROLE_JOY, ROLE_CAM, ROLE_BTN, ROLE_RSTICK };
struct Touch {
    bool active = false;
    int32_t id = -1;
    TouchRole role = ROLE_NONE;
    int btn = -1;
    float x = 0, y = 0;       // current
    float ox = 0, oy = 0;     // joystick origin
    float lx = 0, ly = 0;     // last camera position
    uint64_t lt_ns = 0;       // last camera move time
};
static const int MAX_TOUCH = 16;
static Touch g_touch[MAX_TOUCH];
static float g_cam_vx = 0, g_cam_vy = 0;      // px/s, smoothed
static uint64_t g_cam_last_ns = 0;
static xex_pad g_gamepad{};                    // physical pad/keyboard
static std::mutex g_input_m;
static uint64_t g_last_touch_ns = 0; // v2.9 idle fade for touch UI
static uint64_t g_last_pad_ns = 0; // v1.0 esconde touch c/ controle BT

// v2.3 online IP entry: engine raises cl_touch_keypad, taps queue keys
// ('0'-'9', 8=erase, 13=OK, 27=back) for the engine to consume.
extern "C" int cl_touch_keypad = 0;
static int g_key_queue[32];
static int g_key_q_head = 0, g_key_q_tail = 0;
static void key_push_locked(int k) {
    int next = (g_key_q_tail + 1) & 31;
    if (next == g_key_q_head) return; // full: drop
    g_key_queue[g_key_q_tail] = k;
    g_key_q_tail = next;
}
// v3.4 holster channel: GUARDAR/SACAR taps queue here (a tap must
// not cycle the weapon, so it is not the Y button); the engine sets
// cl_touch_holstered so the label flips.
extern "C" int cl_touch_holstered = 0;
// v3.16: engine reports foot/vehicle/heli/moto so labels flip
// (PULAR<->NITRO<->FOGUETE, CORRER<->FREIO<->EMPINAR...).
extern "C" int cl_touch_mode = 0;
extern "C" int cl_touch_menu = 0;      // engine: menu/pausa/mapa aberto
extern "C" int cl_touch_can_enter = 0; // engine: ha veiculo/porta perto
static bool btn_visible(const Btn &b) {
    int m = cl_touch_menu ? 4 : cl_touch_mode;
    if (!(b.modes & (1 << m))) return false;
    return !(m == 0 && b.bits == XEX_PAD_Y && !cl_touch_can_enter);
}
// v0.9.1: botao ASSIST segurado (roda de assistencia do touch)
extern "C" int cl_touch_assist_held = 0;
static int g_holster_queue = 0;
extern "C" int cl_touch_holster_pop() {
    std::lock_guard<std::mutex> lk(g_input_m);
    if (g_holster_queue <= 0) return 0;
    g_holster_queue--;
    return 1;
}
extern "C" int cl_touch_key_pop() {
    std::lock_guard<std::mutex> lk(g_input_m);
    if (g_key_q_head == g_key_q_tail) return 0;
    int k = g_key_queue[g_key_q_head];
    g_key_q_head = (g_key_q_head + 1) & 31;
    return k;
}
// Keypad geometry: 4 cols x 4 rows bottom-right. Returns key or 0.
static int keypad_hit(float x, float y, int w, int h) {
    float u = (float)(w < h ? w : h);
    float kw = 0.62f * u, kh = 0.78f * u;
    float x0 = (float)w - kw - 0.03f * u, y0 = (float)h - kh - 0.03f * u;
    if (x < x0 || y < y0 || x > x0 + kw || y > y0 + kh) return 0;
    int col = (int)((x - x0) / (kw / 4.0f));
    int row = (int)((y - y0) / (kh / 4.0f));
    if (col < 0) col = 0; if (col > 3) col = 3;
    if (row < 0) row = 0; if (row > 3) row = 3;
    static const int KEYS[4][4] = {
        {'1', '2', '3', 8},   // 8 = APAGAR
        {'4', '5', '6', 27},  // 27 = VOLTAR
        {'7', '8', '9', 13},  // 13 = OK (tall feel via label)
        {'0', '0', 13, 13},
    };
    return KEYS[row][col];
}

static Touch *touch_find(int32_t id) {
    for (auto &t : g_touch) if (t.active && t.id == id) return &t;
    return nullptr;
}
static Touch *touch_alloc(int32_t id) {
    for (auto &t : g_touch) if (!t.active) {
        t = Touch{}; t.active = true; t.id = id; return &t;
    }
    return nullptr;
}
static int btn_hit(float x, float y) {
    int best = -1;
    float best_d = 1.38f * 1.38f; // area de toque maior que o desenho
    for (int i = 0; i < g_nbtns; i++) {
        const Btn &b = g_btns[i];
        if (!btn_visible(b)) continue;
        float dx = (x - b.cx) / b.wide, dy = y - b.cy;
        float d = (dx * dx + dy * dy) / (b.r * b.r);
        if (d <= best_d) { best_d = d; best = i; } // o mais proximo
    }
    return best;
}
static bool joy_active_locked() {
    for (auto &t : g_touch) if (t.active && t.role == ROLE_JOY) return true;
    return false;
}

// ------------------------------------------------------- overlay drawing
// Tiny 3x5 font (rows of 3 bits), enough for the pt-BR button labels.
static const uint8_t *glyph(char c) {
    static const uint8_t A[5]={2,5,7,5,5}, B[5]={6,5,6,5,6}, C[5]={3,4,4,4,3},
        D[5]={6,5,5,5,6}, E[5]={7,4,6,4,7}, F[5]={7,4,6,4,4}, G[5]={3,4,5,5,3},
        H[5]={5,5,7,5,5}, I[5]={7,2,2,2,7}, J[5]={1,1,1,5,2}, K[5]={5,6,4,6,5},
        L[5]={4,4,4,4,7}, M[5]={5,7,7,5,5}, N[5]={5,7,7,7,5}, O[5]={2,5,5,5,2},
        P[5]={6,5,6,4,4}, Q[5]={2,5,5,6,3}, R[5]={6,5,6,5,5}, S[5]={3,4,2,1,6},
        T[5]={7,2,2,2,2}, U[5]={5,5,5,5,7}, V[5]={5,5,5,5,2}, W[5]={5,5,7,7,5},
        X[5]={5,5,2,5,5}, Y[5]={5,5,2,2,2}, Z[5]={7,1,2,4,7},
        UP[5]={2,5,0,0,0}, DN[5]={0,5,5,5,2}, SL[5]={1,1,2,4,4},
        D0[5]={7,5,5,5,7}, D1[5]={2,6,2,2,7}, D2[5]={7,1,7,4,7},
        D3[5]={7,1,3,1,7}, D4[5]={5,5,7,1,1}, D5[5]={7,4,7,1,7},
        D6[5]={7,4,7,5,7}, D7[5]={7,1,2,2,2}, D8[5]={7,5,7,5,7},
        D9[5]={7,5,7,1,7},
        DA[5]={0,0,7,0,0}, SP[5]={0,0,0,0,0};
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    switch (c) {
        case 'A': return A; case 'B': return B; case 'C': return C;
        case 'D': return D; case 'E': return E; case 'F': return F;
        case 'G': return G; case 'H': return H; case 'I': return I;
        case 'J': return J; case 'K': return K; case 'L': return L;
        case 'M': return M; case 'N': return N; case 'O': return O;
        case 'P': return P; case 'Q': return Q; case 'R': return R;
        case 'S': return S; case 'T': return T; case 'U': return U;
        case 'V': return V; case 'W': return W; case 'X': return X;
        case 'Y': return Y; case 'Z': return Z;
        case '^': return UP; case 'v': return DN;
        case '0': return D0; case '1': return D1; case '2': return D2;
        case '3': return D3; case '4': return D4; case '5': return D5;
        case '6': return D6; case '7': return D7; case '8': return D8;
        case '9': return D9;
        case '/': return SL; case '-': return DA;
        default: return SP;
    }
}

// Alpha-blend one pixel (memory bytes R,G,B,A).
static inline void blend_px(uint32_t *p, int r, int g, int b, int a) {
    if (a <= 0) return;
    if (a >= 255) { *p = 0xff000000u | (uint32_t)(b << 16) | (uint32_t)(g << 8) | (uint32_t)r; return; }
    uint32_t d = *p;
    int dr = (int)(d & 0xff), dg = (int)((d >> 8) & 0xff), db = (int)((d >> 16) & 0xff);
    int ia = 255 - a;
    dr = (r * a + dr * ia) / 255; dg = (g * a + dg * ia) / 255; db = (b * a + db * ia) / 255;
    *p = 0xff000000u | (uint32_t)(db << 16) | (uint32_t)(dg << 8) | (uint32_t)dr;
}

static void fill_circle(uint32_t *px, int w, int h, float cx, float cy, float r,
                        int cr, int cg, int cb, int a) {
    int x0 = (int)(cx - r) - 1, x1 = (int)(cx + r) + 1;
    int y0 = (int)(cy - r) - 1, y1 = (int)(cy + r) + 1;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > w - 1) x1 = w - 1; if (y1 > h - 1) y1 = h - 1;
    for (int y = y0; y <= y1; y++) {
        float dy = (float)y - cy;
        uint32_t *row = px + (size_t)y * (size_t)w;
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x - cx;
            float d2 = dx * dx + dy * dy;
            if (d2 <= r * r) blend_px(&row[x], cr, cg, cb, a);
        }
    }
}
static void ring_circle(uint32_t *px, int w, int h, float cx, float cy, float r,
                        float thick, int cr, int cg, int cb, int a) {
    int x0 = (int)(cx - r) - 2, x1 = (int)(cx + r) + 2;
    int y0 = (int)(cy - r) - 2, y1 = (int)(cy + r) + 2;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > w - 1) x1 = w - 1; if (y1 > h - 1) y1 = h - 1;
    float ri = r - thick; if (ri < 0) ri = 0;
    for (int y = y0; y <= y1; y++) {
        float dy = (float)y - cy;
        uint32_t *row = px + (size_t)y * (size_t)w;
        for (int x = x0; x <= x1; x++) {
            float dx = (float)x - cx;
            float d2 = dx * dx + dy * dy;
            if (d2 <= r * r && d2 >= ri * ri) blend_px(&row[x], cr, cg, cb, a);
        }
    }
}
static void fill_ellipse(uint32_t *px, int w, int h, float cx, float cy,
                         float rx, float ry, int cr, int cg, int cb, int a) {
    int x0 = (int)(cx - rx) - 1, x1 = (int)(cx + rx) + 1;
    int y0 = (int)(cy - ry) - 1, y1 = (int)(cy + ry) + 1;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > w - 1) x1 = w - 1; if (y1 > h - 1) y1 = h - 1;
    for (int y = y0; y <= y1; y++) {
        float dy = ((float)y - cy) / ry;
        uint32_t *row = px + (size_t)y * (size_t)w;
        for (int x = x0; x <= x1; x++) {
            float dx = ((float)x - cx) / rx;
            if (dx * dx + dy * dy <= 1.0f) blend_px(&row[x], cr, cg, cb, a);
        }
    }
}
static void ring_ellipse(uint32_t *px, int w, int h, float cx, float cy,
                         float rx, float ry, float thick,
                         int cr, int cg, int cb, int a) {
    int x0 = (int)(cx - rx) - 2, x1 = (int)(cx + rx) + 2;
    int y0 = (int)(cy - ry) - 2, y1 = (int)(cy + ry) + 2;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > w - 1) x1 = w - 1; if (y1 > h - 1) y1 = h - 1;
    for (int y = y0; y <= y1; y++) {
        float dy = ((float)y - cy) / ry;
        uint32_t *row = px + (size_t)y * (size_t)w;
        for (int x = x0; x <= x1; x++) {
            float dx = ((float)x - cx) / rx;
            float d = sqrtf(dx * dx + dy * dy);
            if (d <= 1.0f && d >= 1.0f - thick / ry)
                blend_px(&row[x], cr, cg, cb, a);
        }
    }
}
static void draw_label(uint32_t *px, int w, int h, const char *s,
                       float cx, float cy, float max_w, int a) {
    int len = (int)strlen(s);
    if (len <= 0) return;
    int scale = (int)(max_w / (float)(len * 4 - 1)); // 3px glyph + 1px gap
    if (scale < 1) scale = 1;
    if (scale > 6) scale = 6;
    int tw = (len * 4 - 1) * scale, th = 5 * scale;
    int x_start = (int)(cx - tw / 2.0f), y_start = (int)(cy - th / 2.0f);
    for (int i = 0; i < len; i++) {
        const uint8_t *g = glyph(s[i]);
        for (int row = 0; row < 5; row++)
            for (int col = 0; col < 3; col++) {
                if (!(g[row] & (4 >> col))) continue;
                for (int sy = 0; sy < scale; sy++)
                    for (int sx = 0; sx < scale; sx++) {
                        int x = x_start + (i * 4 + col) * scale + sx;
                        int y = y_start + row * scale + sy;
                        if (x >= 0 && x < w && y >= 0 && y < h)
                            blend_px(&px[(size_t)y * (size_t)w + x], 255, 255, 255, a);
                    }
            }
    }
}

// Drawn in present() after the engine blit, on the linear frame.
static void draw_overlay(uint32_t *px, int w, int h) {
    std::lock_guard<std::mutex> lk(g_input_m);
    layout_locked(w, h);
    float u = (float)(w < h ? w : h);
    // v2.9: touch UI fades when unused (>4 s), back to full on touch.
    // Never below 50% so menus stay usable.
    float idle_s = g_last_touch_ns
        ? (float)(now_ns() - g_last_touch_ns) / 1.0e9f : 0.0f;
    float fade = idle_s < 4.0f ? 1.0f
                 : idle_s > 6.0f ? 0.5f : 1.0f - (idle_s - 4.0f) * 0.25f;
    auto A = [&](int a) { return (int)(a * fade); };
    // v1.0: controle Bluetooth em uso esconde o touch (volta ao tocar)
    if (g_last_pad_ns && idle_s > 1.0f &&
        (float)(now_ns() - g_last_pad_ns) / 1.0e9f < 4.0f &&
        !cl_touch_keypad)
        return;
    // joystick: base ring at origin (or hint ring bottom-left) + knob
    bool joy_drawn = false;
    for (auto &t : g_touch) {
        if (!t.active || t.role != ROLE_JOY) continue;
        float R = 0.14f * u;
        fill_circle(px, w, h, t.ox, t.oy, R, 20, 20, 30, A(50));
        ring_circle(px, w, h, t.ox, t.oy, R, 2.0f, 255, 255, 255, A(85));
        float dx = t.x - t.ox, dy = t.y - t.oy;
        float d = sqrtf(dx * dx + dy * dy);
        float kx = t.x, ky = t.y;
        if (d > R) { kx = t.ox + dx / d * R; ky = t.oy + dy / d * R; }
        fill_circle(px, w, h, kx, ky, 0.048f * u, 255, 255, 255, A(105));
        joy_drawn = true;
    }
    if (!joy_drawn && !cl_touch_menu) {
        float cx = 0.17f * u, cy = (float)h - 0.20f * u, R = 0.14f * u;
        ring_circle(px, w, h, cx, cy, R, 2.0f, 255, 255, 255, A(48));
        fill_circle(px, w, h, cx, cy, 0.048f * u, 255, 255, 255, A(48));
    }
    // v1.0 analogico direito virtual: base + knob
    if (!cl_touch_keypad && g_rstick_r > 0) {
        float R = g_rstick_r;
        fill_circle(px, w, h, g_rstick_cx, g_rstick_cy, R, 20, 20, 30, A(50));
        ring_circle(px, w, h, g_rstick_cx, g_rstick_cy, R, 2.0f,
                    255, 255, 255, A(85));
        float kx = g_rstick_cx, ky = g_rstick_cy;
        for (auto &t : g_touch) {
            if (!t.active || t.role != ROLE_RSTICK) continue;
            float dx = t.x - g_rstick_cx, dy = t.y - g_rstick_cy;
            float d = sqrtf(dx * dx + dy * dy);
            if (d > R) { dx = dx / d * R; dy = dy / d * R; }
            kx = g_rstick_cx + dx; ky = g_rstick_cy + dy;
        }
        fill_circle(px, w, h, kx, ky, 0.046f * u, 255, 255, 255, A(105));
    }
    if (cl_touch_keypad) {
        // numeric keypad for IP+code entry (bottom-right 4x4 grid)
        float kw = 0.62f * u, kh = 0.78f * u;
        float x0 = (float)w - kw - 0.03f * u, y0 = (float)h - kh - 0.03f * u;
        static const char *LABELS[4][4] = {
            {"1", "2", "3", "APAGAR"},
            {"4", "5", "6", "VOLTAR"},
            {"7", "8", "9", "OK"},
            {"0", "0", "OK", "OK"},
        };
        for (int row = 0; row < 4; row++)
            for (int col = 0; col < 4; col++) {
                float cx = x0 + kw * (col + 0.5f) / 4.0f;
                float cy = y0 + kh * (row + 0.5f) / 4.0f;
                float r = kw / 8.0f * 0.92f;
                bool ok_key = (row >= 2 && col >= 2) || (row == 3 && col == 1);
                fill_circle(px, w, h, cx, cy, r,
                            ok_key ? 30 : 15, ok_key ? 90 : 15,
                            ok_key ? 40 : 25, 150);
                ring_circle(px, w, h, cx, cy, r, 3.0f, 255, 255, 255, 160);
                draw_label(px, w, h, LABELS[row][col], cx, cy, r * 1.8f, 255);
            }
        return; // keypad replaces joystick/buttons while typing
    }
    // buttons
    for (int i = 0; i < g_nbtns; i++) {
        bool held = false;
        for (auto &t : g_touch)
            if (t.active && t.role == ROLE_BTN && t.btn == i) held = true;
        const Btn &b = g_btns[i];
        if (!btn_visible(b)) continue;
        if (held) fill_ellipse(px, w, h, b.cx, b.cy, b.r * b.wide, b.r,
                               255, 180, 40, 165);
        else      fill_ellipse(px, w, h, b.cx, b.cy, b.r * b.wide, b.r,
                               b.cr, b.cg, b.cb, A(78));
        ring_ellipse(px, w, h, b.cx, b.cy, b.r * b.wide, b.r, 2.0f,
                     255, 255, 255, held ? 220 : A(88));
        const char *label = b.label;
        if (b.action == 1)
            label = cl_touch_holstered ? "SACAR" : "GUARDAR";
        draw_label(px, w, h, label, b.cx, b.cy, b.r * b.wide * 1.7f,
                   held ? 255 : A(185));
        // nome do botao Xbox embaixo: as mensagens do jogo usam ele
        const char *tag = b.trigger == 1 ? "LT" : b.trigger == 2 ? "RT"
            : b.bits == XEX_PAD_A ? "A" : b.bits == XEX_PAD_B ? "B"
            : b.bits == XEX_PAD_X ? "X" : b.bits == XEX_PAD_Y ? "Y"
            : b.bits == XEX_PAD_LB ? "LB" : b.bits == XEX_PAD_RB ? "RB" : nullptr;
        if (tag && !cl_touch_menu)
            draw_label(px, w, h, tag, b.cx, b.cy + b.r * 0.58f, b.r * 0.5f, A(140));
    }
}

// ------------------------------------------------------------ input core
static void touch_down_locked(int32_t id, float x, float y) {
    g_last_touch_ns = now_ns();
    Touch *t = touch_alloc(id);
    if (!t) return;
    t->x = t->ox = t->lx = x;
    t->y = t->oy = t->ly = y;
    t->lt_ns = now_ns();
    if (cl_touch_keypad) {
        int k = keypad_hit(x, y, g_layout_w, g_layout_h);
        if (k) key_push_locked(k);
        t->role = ROLE_NONE;
        return;
    }
    int b = btn_hit(x, y);
    if (b >= 0) {
        t->role = ROLE_BTN; t->btn = b;
        if (g_btns[b].action == 1) g_holster_queue++; // holster tap
        return;
    }
    int w = g_layout_w, h = g_layout_h;
    if (g_rstick_r > 0) {
        float dx = x - g_rstick_cx, dy = y - g_rstick_cy;
        float rr = g_rstick_r * 1.30f;
        bool busy = false;
        for (auto &o : g_touch)
            if (o.active && o.role == ROLE_RSTICK) busy = true;
        if (!busy && dx * dx + dy * dy <= rr * rr) {
            t->role = ROLE_RSTICK;
            t->ox = g_rstick_cx; t->oy = g_rstick_cy;
            return;
        }
    }
    if (w > 0 && x < w * 0.42f && y > h * 0.35f && !joy_active_locked()) {
        t->role = ROLE_JOY; return;
    }
    if (w > 0 && x >= w * 0.42f) { t->role = ROLE_CAM; return; }
    t->role = ROLE_NONE; // top-left outside menu cluster: ignore
}
static void touch_move_locked(int32_t id, float x, float y) {
    g_last_touch_ns = now_ns();
    Touch *t = touch_find(id);
    if (!t) return;
    uint64_t now = now_ns();
    // a pe, da para mirar arrastando o dedo que segura ATIRAR/MIRAR
    if (t->role == ROLE_CAM ||
        (t->role == ROLE_BTN && cl_touch_mode == 0 && !cl_touch_menu &&
         g_btns[t->btn].trigger)) {
        float dt = (float)(now - t->lt_ns) / 1e9f;
        if (dt > 0.001f && dt < 0.25f) {
            float vx = (x - t->lx) / dt, vy = (y - t->ly) / dt;
            // clamp wild spikes, smooth (fast attack)
            vx = fmaxf(-4000.0f, fminf(4000.0f, vx));
            vy = fmaxf(-4000.0f, fminf(4000.0f, vy));
            g_cam_vx = g_cam_vx * 0.35f + vx * 0.65f;
            g_cam_vy = g_cam_vy * 0.35f + vy * 0.65f;
            g_cam_last_ns = now;
        }
    } else if (t->role == ROLE_JOY) {
        // origin follows once the finger leaves the joystick radius,
        // so direction changes stay responsive (dynamic origin)
        float u = (float)(g_layout_w < g_layout_h ? g_layout_w : g_layout_h);
        float R = 0.14f * u;
        float dx = x - t->ox, dy = y - t->oy;
        float d = sqrtf(dx * dx + dy * dy);
        if (d > R && d > 0.0f) { t->ox = x - dx / d * R; t->oy = y - dy / d * R; }
    }
    t->x = x; t->y = y; t->lx = x; t->ly = y; t->lt_ns = now;
}
static void touch_up_locked(int32_t id) {
    Touch *t = touch_find(id);
    if (t) t->active = false;
}

static int16_t clamp_stick(float v) {
    if (v > 32767.0f) return 32767;
    if (v < -32768.0f) return -32768;
    return (int16_t)v;
}

extern "C" int xex_input_get(int port, xex_pad *pad) {
    if (!pad) return -1;
    memset(pad, 0, sizeof(*pad));
    if (port != 0) return -1;
    bool resumed, destroy;
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        resumed = g_app.resumed;
        destroy = g_app.destroy_requested;
    }
    if (destroy) { // let the engine's Back+Start exit path run
        pad->buttons = XEX_PAD_BACK | XEX_PAD_START;
        return 0;
    }
    if (!resumed) return 0; // zeroed while paused
    std::lock_guard<std::mutex> lk(g_input_m);
    cl_touch_assist_held = 0;
    bool wheel = false;
    float wheel_x = 0, wheel_y = 0;
    // touch buttons
    for (auto &t : g_touch) {
        if (!t.active) continue;
        if (t.role == ROLE_BTN && t.btn >= 0 && t.btn < g_nbtns) {
            pad->buttons |= g_btns[t.btn].bits;
            if (g_btns[t.btn].action == 9) cl_touch_assist_held = 1;
            if (g_btns[t.btn].trigger == 1) pad->left_trigger = 255;
            if (g_btns[t.btn].trigger == 2) pad->right_trigger = 255;
            if (g_btns[t.btn].bits == XEX_PAD_LB && !cl_touch_menu) {
                // segurar ARMAS e arrastar = escolher na roda
                float u = (float)(g_layout_w < g_layout_h ? g_layout_w : g_layout_h);
                float dx = (t.x - t.ox) / (0.12f * u), dy = (t.y - t.oy) / (0.12f * u);
                float d = sqrtf(dx * dx + dy * dy);
                if (d > 0.35f) {
                    if (d > 1.0f) { dx /= d; dy /= d; }
                    wheel = true; wheel_x = dx; wheel_y = dy;
                }
            }
        } else if (t.role == ROLE_JOY) {
            float u = (float)(g_layout_w < g_layout_h ? g_layout_w : g_layout_h);
            float R = 0.14f * u;
            if (R > 1.0f) {
                float dx = (t.x - t.ox) / R, dy = (t.y - t.oy) / R;
                float d = sqrtf(dx * dx + dy * dy);
                if (d > 1.0f) { dx /= d; dy /= d; d = 1.0f; }
                if (d < 0.12f) { dx = dy = 0; } // zona morta
                else { float k = (d - 0.12f) / 0.88f / d; dx *= k; dy *= k; }
                pad->lx = clamp_stick(dx * 32767.0f);
                pad->ly = clamp_stick(-dy * 32767.0f); // up = positive
            }
        }
    }
    // v1.0 analogico direito virtual -> rx/ry (camera e rodas)
    bool rstick = false;
    for (auto &t : g_touch) {
        if (!t.active || t.role != ROLE_RSTICK || g_rstick_r <= 1.0f)
            continue;
        float dx = (t.x - g_rstick_cx) / g_rstick_r;
        float dy = (t.y - g_rstick_cy) / g_rstick_r;
        float d = sqrtf(dx * dx + dy * dy);
        if (d > 1.0f) { dx /= d; dy /= d; d = 1.0f; }
        if (d < 0.12f) { dx = dy = 0; }
        else { float k = (d - 0.12f) / 0.88f / d; dx *= k; dy *= k; }
        pad->rx = clamp_stick(dx * 32767.0f);
        pad->ry = clamp_stick(-dy * 32767.0f);
        rstick = true;
    }
    // camera drag -> right stick velocity, decaying after last move
    {
        uint64_t now = now_ns();
        float idle = (float)(now - g_cam_last_ns) / 1e9f;
        float decay = idle > 0.08f ? expf(-(idle - 0.08f) * 14.0f) : 1.0f;
        const float K = 20.0f; // ~1600 px/s drag = full stick
        if (!rstick) {
            pad->rx = clamp_stick(g_cam_vx * decay * K);
            pad->ry = clamp_stick(-g_cam_vy * decay * K);
        }
        if (idle > 0.6f) { g_cam_vx = 0; g_cam_vy = 0; }
    }
    if (wheel) {
        pad->rx = clamp_stick(wheel_x * 32767.0f);
        pad->ry = clamp_stick(-wheel_y * 32767.0f);
    }
    // merge physical gamepad / keyboard
    pad->buttons |= g_gamepad.buttons;
    if (g_gamepad.left_trigger > pad->left_trigger) pad->left_trigger = g_gamepad.left_trigger;
    if (g_gamepad.right_trigger > pad->right_trigger) pad->right_trigger = g_gamepad.right_trigger;
    if (pad->lx == 0 && pad->ly == 0) { pad->lx = g_gamepad.lx; pad->ly = g_gamepad.ly; }
    if (g_gamepad.rx != 0 || g_gamepad.ry != 0) { pad->rx = g_gamepad.rx; pad->ry = g_gamepad.ry; }
    return 0;
}

// Physical gamepad / keyboard events (bonus; touch is primary).
static bool handle_key_event(AInputEvent *ev) {
    int32_t code = AKeyEvent_getKeyCode(ev);
    int32_t action = AKeyEvent_getAction(ev);
    bool down = (action == AKEY_EVENT_ACTION_DOWN);
    uint16_t bit = 0;
    int trigger = 0;
    switch (code) {
        case AKEYCODE_DPAD_UP: bit = XEX_PAD_UP; break;
        case AKEYCODE_DPAD_DOWN: bit = XEX_PAD_DOWN; break;
        case AKEYCODE_DPAD_LEFT: bit = XEX_PAD_LEFT; break;
        case AKEYCODE_DPAD_RIGHT: bit = XEX_PAD_RIGHT; break;
        case AKEYCODE_BUTTON_A: case AKEYCODE_ENTER: case AKEYCODE_SPACE:
            bit = XEX_PAD_A; break;
        case AKEYCODE_BUTTON_B: case AKEYCODE_BACK: bit = XEX_PAD_B; break;
        case AKEYCODE_BUTTON_X: bit = XEX_PAD_X; break;
        case AKEYCODE_BUTTON_Y: bit = XEX_PAD_Y; break;
        case AKEYCODE_BUTTON_L1: bit = XEX_PAD_LB; break;
        case AKEYCODE_BUTTON_R1: bit = XEX_PAD_RB; break;
        case AKEYCODE_BUTTON_START: case AKEYCODE_MENU: bit = XEX_PAD_START; break;
        case AKEYCODE_BUTTON_SELECT: bit = XEX_PAD_BACK; break;
        case AKEYCODE_BUTTON_THUMBL: bit = XEX_PAD_LTHUMB; break;
        case AKEYCODE_BUTTON_THUMBR: bit = XEX_PAD_RTHUMB; break;
        case AKEYCODE_BUTTON_L2: trigger = 1; break;
        case AKEYCODE_BUTTON_R2: trigger = 2; break;
        default: return false; // volume etc.: let the system handle it
    }
    std::lock_guard<std::mutex> lk(g_input_m);
    g_last_pad_ns = now_ns();
    if (bit) {
        if (down) g_gamepad.buttons |= bit;
        else g_gamepad.buttons &= (uint16_t)~bit;
    }
    if (trigger == 1) g_gamepad.left_trigger = down ? 255 : 0;
    if (trigger == 2) g_gamepad.right_trigger = down ? 255 : 0;
    return true;
}

static bool handle_motion_event(AInputEvent *ev) {
    int32_t source = AInputEvent_getSource(ev);
    int32_t action = AMotionEvent_getAction(ev);
    int32_t masked = action & AMOTION_EVENT_ACTION_MASK;
    if (source & AINPUT_SOURCE_JOYSTICK) {
        if (masked != AMOTION_EVENT_ACTION_MOVE) return false;
        auto axis = [&](int32_t a) { return AMotionEvent_getAxisValue(ev, a, 0); };
        std::lock_guard<std::mutex> lk(g_input_m);
        g_last_pad_ns = now_ns();
        g_gamepad.lx = clamp_stick(axis(AMOTION_EVENT_AXIS_X) * 32767.0f);
        g_gamepad.ly = clamp_stick(-axis(AMOTION_EVENT_AXIS_Y) * 32767.0f);
        g_gamepad.rx = clamp_stick(axis(AMOTION_EVENT_AXIS_Z) * 32767.0f);
        g_gamepad.ry = clamp_stick(-axis(AMOTION_EVENT_AXIS_RZ) * 32767.0f);
        float lt = fmaxf(axis(AMOTION_EVENT_AXIS_LTRIGGER), axis(AMOTION_EVENT_AXIS_BRAKE));
        float rt = fmaxf(axis(AMOTION_EVENT_AXIS_RTRIGGER), axis(AMOTION_EVENT_AXIS_GAS));
        if (lt > 0.05f) g_gamepad.left_trigger = (uint8_t)(fminf(lt, 1.0f) * 255.0f);
        else if (g_gamepad.left_trigger != 255) g_gamepad.left_trigger = 0;
        if (rt > 0.05f) g_gamepad.right_trigger = (uint8_t)(fminf(rt, 1.0f) * 255.0f);
        else if (g_gamepad.right_trigger != 255) g_gamepad.right_trigger = 0;
        // hat switch -> d-pad
        float hx = axis(AMOTION_EVENT_AXIS_HAT_X), hy = axis(AMOTION_EVENT_AXIS_HAT_Y);
        g_gamepad.buttons &= (uint16_t)~(XEX_PAD_LEFT | XEX_PAD_RIGHT | XEX_PAD_UP | XEX_PAD_DOWN);
        if (hx < -0.5f) g_gamepad.buttons |= XEX_PAD_LEFT;
        if (hx > 0.5f) g_gamepad.buttons |= XEX_PAD_RIGHT;
        if (hy < -0.5f) g_gamepad.buttons |= XEX_PAD_UP;
        if (hy > 0.5f) g_gamepad.buttons |= XEX_PAD_DOWN;
        return true;
    }
    // touch (also mouse/stylus, treated the same)
    int win_w = 0, win_h = 0;
    {
        std::lock_guard<std::mutex> alk(g_app.m);
        win_w = g_app.win_w; win_h = g_app.win_h;
    }
    std::lock_guard<std::mutex> lk(g_input_m);
    if (win_w > 0) layout_locked(win_w, win_h);
    size_t count = AMotionEvent_getPointerCount(ev);
    switch (masked) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN: {
            size_t i = (size_t)((action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
                                AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
            if (i < count)
                touch_down_locked(AMotionEvent_getPointerId(ev, i),
                                  AMotionEvent_getX(ev, i), AMotionEvent_getY(ev, i));
            return true;
        }
        case AMOTION_EVENT_ACTION_MOVE:
            for (size_t i = 0; i < count; i++)
                touch_move_locked(AMotionEvent_getPointerId(ev, i),
                                  AMotionEvent_getX(ev, i), AMotionEvent_getY(ev, i));
            return true;
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_POINTER_UP: {
            size_t i = (size_t)((action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
                                AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
            if (i < count) touch_up_locked(AMotionEvent_getPointerId(ev, i));
            return true;
        }
        case AMOTION_EVENT_ACTION_CANCEL:
            for (auto &t : g_touch) t.active = false;
            g_cam_vx = g_cam_vy = 0;
            return true;
        default:
            return false;
    }
}

static void *input_thread_main(void *) {
    ALooper *looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        g_app.input_looper = looper;
    }
    AInputQueue *attached = nullptr;
    for (;;) {
        {
            std::lock_guard<std::mutex> lk(g_app.m);
            if (g_app.destroy_requested && g_app.game_done.load()) break;
            if (g_app.queue != attached) {
                if (attached) AInputQueue_detachLooper(attached);
                attached = g_app.queue;
                if (attached)
                    AInputQueue_attachLooper(attached, looper, 1, nullptr, nullptr);
            }
        }
        int ident = ALooper_pollOnce(attached ? 100 : 50, nullptr, nullptr, nullptr);
        if (ident != 1 || !attached) continue;
        AInputEvent *ev = nullptr;
        while (AInputQueue_getEvent(attached, &ev) >= 0) {
            if (AInputQueue_preDispatchEvent(attached, ev)) continue;
            bool handled = false;
            int32_t type = AInputEvent_getType(ev);
            if (type == AINPUT_EVENT_TYPE_MOTION) handled = handle_motion_event(ev);
            else if (type == AINPUT_EVENT_TYPE_KEY) handled = handle_key_event(ev);
            AInputQueue_finishEvent(attached, ev, handled ? 1 : 0);
        }
    }
    if (attached) AInputQueue_detachLooper(attached);
    return nullptr;
}

// ------------------------------------------------------------------ video
extern "C" {
int xex_video_native = 1;            // ignored on Android
int xex_video_force_width = 0;       // ignored on Android
int xex_video_force_height = 0;      // ignored on Android
int xex_video_scaler_via_kernel = 0; // ignored on Android
void (*xex_video_trace)(const char *fmt, ...) = nullptr;
}

static char g_video_error[128] = "no window yet";
static ANativeWindow_Buffer g_locked{};
static bool g_have_lock = false;
static bool g_direct = false;        // engine writes straight into surface
static bool g_swizzle = false;       // surface is BGRA, intermediate is RGBA
static uint32_t *g_inter = nullptr;  // intermediate/dummy framebuffer
static int g_inter_w = 0, g_inter_h = 0;
static int g_frame_w = 640, g_frame_h = 480;

static uint32_t *ensure_inter(int w, int h) {
    if (g_inter && g_inter_w == w && g_inter_h == h) return g_inter;
    free(g_inter);
    g_inter = (uint32_t *)calloc((size_t)w * (size_t)h, sizeof(uint32_t));
    g_inter_w = w; g_inter_h = h;
    return g_inter;
}

extern "C" int xex_video_init(void) {
    // The window may not exist yet; begin() waits for it. Never fail here,
    // or the engine would exit before the first surface arrives.
    LOGI("xex_video_init");
    return 0;
}
extern "C" const char *xex_video_error(void) { return g_video_error; }
extern "C" int xex_video_guide_visible(void) { return 0; }
extern "C" void xex_video_dump_registers(const char *) {}
extern "C" uint32_t xex_video_read_register(uint32_t) { return 0; }
extern "C" void xex_video_write_register(uint32_t, uint32_t) {}
extern "C" void xex_video_dump_lut(void) {}
extern "C" void xex_video_shutdown(void) {
    if (g_have_lock) {
        ANativeWindow *win;
        { std::lock_guard<std::mutex> lk(g_app.m); win = g_app.window; }
        if (win) ANativeWindow_unlockAndPost(win);
        g_have_lock = false;
    }
}

extern "C" xex_frame xex_video_begin(void) {
    for (;;) {
        ANativeWindow *win = nullptr;
        bool resumed = false, destroy = false;
        {
            std::lock_guard<std::mutex> lk(g_app.m);
            win = g_app.window;
            resumed = g_app.resumed;
            destroy = g_app.destroy_requested;
            if (win) ANativeWindow_acquire(win);
        }
        if (destroy || !win || !resumed) {
            if (win) ANativeWindow_release(win);
            if (destroy) break;      // dummy frame; input synthesizes exit
            sleep_ms(50);            // paused/windowless: do not busy-spin
            continue;
        }
        ANativeWindow_Buffer buf{};
        if (ANativeWindow_lock(win, &buf, nullptr) != 0) {
            ANativeWindow_release(win);
            snprintf(g_video_error, sizeof(g_video_error), "ANativeWindow_lock failed");
            sleep_ms(16);
            continue;
        }
        // Keep the acquired reference until present() posts, so the
        // window cannot be freed under the locked buffer.
        g_locked = buf;
        g_have_lock = true;
        g_frame_w = buf.width;
        g_frame_h = buf.height;
        {
            std::lock_guard<std::mutex> lk(g_app.m);
            g_app.win_w = buf.width;
            g_app.win_h = buf.height;
        }
        bool rgba = (buf.format == WINDOW_FORMAT_RGBA_8888 ||
                     buf.format == WINDOW_FORMAT_RGBX_8888);
        // AHARDWAREBUFFER_FORMAT_B8G8R8A8_UNORM (no WINDOW_FORMAT_* alias)
        g_swizzle = (buf.format == 5);
        g_direct = rgba && buf.stride == buf.width;
        xex_frame f;
        f.pitch = buf.width;
        f.window_x = 0; f.window_y = 0;
        f.window_width = buf.width;
        f.window_height = buf.height;
        f.pixels = g_direct ? (uint32_t *)buf.bits
                            : ensure_inter(buf.width, buf.height);
        if (!f.pixels) f.pixels = ensure_inter(640, 480);
        // stash the acquired window in a file-scope slot for present()
        extern ANativeWindow *g_locked_window;
        g_locked_window = win;
        return f;
    }
    // dummy frame (destroy path)
    xex_frame f;
    f.pixels = ensure_inter(g_frame_w, g_frame_h);
    f.pitch = g_frame_w;
    f.window_x = 0; f.window_y = 0;
    f.window_width = g_frame_w;
    f.window_height = g_frame_h;
    g_have_lock = false;
    return f;
}
ANativeWindow *g_locked_window = nullptr;

extern "C" void xex_video_present(void) {
    if (!g_have_lock || !g_locked_window) return; // dummy frame: no-op
    int w = g_locked.width, h = g_locked.height;
    if (g_direct) {
        draw_overlay((uint32_t *)g_locked.bits, w, h);
    } else if (g_inter) {
        draw_overlay(g_inter, w, h);
        uint32_t *dst = (uint32_t *)g_locked.bits;
        int stride = g_locked.stride;
        for (int y = 0; y < h; y++) {
            const uint32_t *src = g_inter + (size_t)y * (size_t)w;
            uint32_t *drow = dst + (size_t)y * (size_t)stride;
            if (g_swizzle) {
                for (int x = 0; x < w; x++) {
                    uint32_t p = src[x]; // R,G,B,A bytes -> B,G,R,A bytes
                    drow[x] = (p & 0xff00ff00u) | ((p & 0xffu) << 16) | ((p >> 16) & 0xffu);
                }
            } else {
                memcpy(drow, src, (size_t)w * sizeof(uint32_t));
            }
        }
    }
    ANativeWindow_unlockAndPost(g_locked_window);
    ANativeWindow_release(g_locked_window);
    g_locked_window = nullptr;
    g_have_lock = false;
}

// ---------------------------------------------------------------- runtime
extern "C" void xex_debug_write(const void *buf, size_t len) {
    if (!buf || len == 0) return;
    char tmp[512];
    size_t n = len < sizeof(tmp) - 1 ? len : sizeof(tmp) - 1;
    memcpy(tmp, buf, n);
    tmp[n] = 0;
    __android_log_write(ANDROID_LOG_DEBUG, LOG_TAG, tmp);
}
extern "C" void xex_mount_devices(void) {}
extern "C" int xex_mount(const char *, const char *) { return 0; }
extern "C" int xex_unmount(const char *) { return 0; }
extern "C" int xex_kernel_path(const char *path, char *out, size_t size) {
    if (!path || !out || size == 0) return -1;
    snprintf(out, size, "%s", path);
    return 0;
}
extern "C" void xex_notify(const char *text) {
    // No Xbox Guide toast on Android; logcat only (documented).
    LOGI("notify: %s", text ? text : "(null)");
}
extern "C" void xex_sleep_ms(unsigned ms) { sleep_ms(ms); }
extern "C" uint64_t xex_timebase(void) { return now_ns(); }
extern "C" uint64_t xex_timebase_freq(void) { return 1000000000ull; }

// ------------------------------------------------------------------ audio
// AAudio float stereo consumer; silent timed consumer as fallback.
static struct Audio {
    std::mutex m;
    float ring[XEX_AUDIO_RING_FRAMES][XEX_AUDIO_CHANNELS * XEX_AUDIO_FRAME_SAMPLES];
    int head = 0, tail = 0, count = 0;      // consumer head, producer tail
    int cur_pos = XEX_AUDIO_FRAME_SAMPLES;  // offset in current frame
    bool cur_valid = false;
    std::atomic<unsigned> callbacks{0};
    std::atomic<unsigned> underruns{0};
    AAudioStream *stream = nullptr;
    std::atomic<bool> silent_run{false};
    bool silent_started = false;
    bool opened = false;
} g_audio;

// Next stereo sample pair from the ring; silence + underrun on empty frame.
static void audio_next_stereo(float *l, float *r) {
    std::lock_guard<std::mutex> lk(g_audio.m);
    if (g_audio.cur_pos >= XEX_AUDIO_FRAME_SAMPLES) {
        g_audio.cur_pos = 0;
        g_audio.callbacks.fetch_add(1);
        if (g_audio.count > 0) {
            g_audio.cur_valid = true;
        } else {
            g_audio.cur_valid = false;
            g_audio.underruns.fetch_add(1);
        }
    }
    if (!g_audio.cur_valid) { *l = 0; *r = 0; }
    else {
        const float *fr = g_audio.ring[g_audio.head];
        int i = g_audio.cur_pos;
        float fl = fr[i], frt = fr[XEX_AUDIO_FRAME_SAMPLES + i];
        float c = fr[2 * XEX_AUDIO_FRAME_SAMPLES + i];
        float bl = fr[4 * XEX_AUDIO_FRAME_SAMPLES + i];
        float br = fr[5 * XEX_AUDIO_FRAME_SAMPLES + i];
        float ml = fl + 0.5f * c + 0.35f * bl;
        float mr = frt + 0.5f * c + 0.35f * br;
        *l = fmaxf(-1.0f, fminf(1.0f, ml));
        *r = fmaxf(-1.0f, fminf(1.0f, mr));
    }
    g_audio.cur_pos++;
    if (g_audio.cur_pos >= XEX_AUDIO_FRAME_SAMPLES && g_audio.cur_valid) {
        g_audio.head = (g_audio.head + 1) % XEX_AUDIO_RING_FRAMES;
        g_audio.count--;
        g_audio.cur_valid = false;
    }
}

static aaudio_data_callback_result_t audio_data_cb(AAudioStream *, void *,
                                                   void *audio_data,
                                                   int32_t num_frames) {
    float *out = (float *)audio_data;
    for (int32_t i = 0; i < num_frames; i++)
        audio_next_stereo(&out[2 * i], &out[2 * i + 1]);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void audio_error_cb(AAudioStream *, void *, aaudio_result_t error) {
    LOGW("AAudio error %d; falling back to silent consumer", (int)error);
    // start silent consumer if not already running
    extern void audio_start_silent();
    audio_start_silent();
}
static void *silent_thread_main(void *) {
    while (g_audio.silent_run.load()) {
        float l, r;
        for (int i = 0; i < XEX_AUDIO_FRAME_SAMPLES; i++) audio_next_stereo(&l, &r);
        struct timespec ts{0, 5333333L}; // 256/48000 s
        nanosleep(&ts, nullptr);
    }
    return nullptr;
}
void audio_start_silent() {
    std::lock_guard<std::mutex> lk(g_audio.m);
    if (g_audio.silent_started) return;
    g_audio.silent_started = true;
    g_audio.silent_run.store(true);
    pthread_t th;
    if (pthread_create(&th, nullptr, silent_thread_main, nullptr) == 0)
        pthread_detach(th);
    else
        g_audio.silent_started = false;
}

extern "C" int xex_audio_open(void) {
    {
        std::lock_guard<std::mutex> lk(g_audio.m);
        if (g_audio.opened) return 0;
        g_audio.opened = true;
        memset(g_audio.ring, 0, sizeof(g_audio.ring));
    }
    AAudioStreamBuilder *builder = nullptr;
    aaudio_result_t res = AAudio_createStreamBuilder(&builder);
    if (res == AAUDIO_OK && builder) {
        AAudioStreamBuilder_setSampleRate(builder, XEX_AUDIO_RATE);
        AAudioStreamBuilder_setChannelCount(builder, 2);
        AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
        // setUsage/setContentType need API 28; minSdk is 26, defaults ok.
        AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
        AAudioStreamBuilder_setDataCallback(builder, audio_data_cb, nullptr);
        AAudioStreamBuilder_setErrorCallback(builder, audio_error_cb, nullptr);
        AAudioStream *stream = nullptr;
        res = AAudioStreamBuilder_openStream(builder, &stream);
        AAudioStreamBuilder_delete(builder);
        if (res == AAUDIO_OK && stream) {
            res = AAudioStream_requestStart(stream);
            if (res == AAUDIO_OK) {
                std::lock_guard<std::mutex> lk(g_audio.m);
                g_audio.stream = stream;
                LOGI("AAudio stream started (%d Hz)", AAudioStream_getSampleRate(stream));
                return 0;
            }
            AAudioStream_close(stream);
        }
    }
    LOGW("AAudio unavailable (res=%d); silent audio consumer", (int)res);
    audio_start_silent();
    return 0; // engine pacing works either way; do not fail the title
}
extern "C" unsigned xex_audio_queued(void) {
    std::lock_guard<std::mutex> lk(g_audio.m);
    return (unsigned)g_audio.count;
}
extern "C" float *xex_audio_next(void) {
    std::lock_guard<std::mutex> lk(g_audio.m);
    if (g_audio.count >= XEX_AUDIO_RING_FRAMES) return nullptr;
    float *fr = g_audio.ring[g_audio.tail];
    // centre/LFE/back start silent per contract; clear whole frame
    memset(fr, 0, sizeof(g_audio.ring[0]));
    return fr;
}
extern "C" void xex_audio_queue(void) {
    std::lock_guard<std::mutex> lk(g_audio.m);
    if (g_audio.count >= XEX_AUDIO_RING_FRAMES) return;
    g_audio.tail = (g_audio.tail + 1) % XEX_AUDIO_RING_FRAMES;
    g_audio.count++;
}
extern "C" unsigned xex_audio_callbacks(void) { return g_audio.callbacks.load(); }
extern "C" unsigned xex_audio_underruns(void) { return g_audio.underruns.load(); }
extern "C" void xex_audio_close(void) {
    AAudioStream *stream = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_audio.m);
        stream = g_audio.stream;
        g_audio.stream = nullptr;
        g_audio.opened = false;
    }
    g_audio.silent_run.store(false);
    if (stream) {
        AAudioStream_requestStop(stream);
        AAudioStream_close(stream);
    }
}
static void audio_set_paused(bool paused) {
    AAudioStream *stream;
    { std::lock_guard<std::mutex> lk(g_audio.m); stream = g_audio.stream; }
    if (!stream) return;
    if (paused) AAudioStream_requestPause(stream);
    else AAudioStream_requestStart(stream);
}

// ------------------------------------------------- v1.1.0 atualizacao
// Ponte JNI p/ os metodos estaticos de MainActivity.java (HTTPS +
// download + instalador). Chamado da thread do jogo; anexa se preciso.
struct JniScope {
    JNIEnv *env = nullptr;
    bool attached = false;
    jclass cls = nullptr;
    bool ok() const { return env && cls; }
    ~JniScope() {
        if (!env) return;
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (cls) env->DeleteLocalRef(cls);
        ANativeActivity *act;
        { std::lock_guard<std::mutex> lk(g_app.m); act = g_app.activity; }
        if (attached && act && act->vm) act->vm->DetachCurrentThread();
    }
};
static JniScope jni_scope() {
    JniScope s;
    ANativeActivity *act;
    { std::lock_guard<std::mutex> lk(g_app.m); act = g_app.activity; }
    if (!act || !act->vm || !act->clazz) return s;
    if (act->vm->GetEnv((void **)&s.env, JNI_VERSION_1_6) != JNI_OK) {
        if (act->vm->AttachCurrentThread(&s.env, nullptr) != JNI_OK) {
            s.env = nullptr; return s;
        }
        s.attached = true;
    }
    s.cls = s.env->GetObjectClass(act->clazz);
    if (s.env->ExceptionCheck()) { s.env->ExceptionClear(); s.cls = nullptr; }
    return s;
}
static jmethodID jni_static(JniScope &s, const char *name, const char *sig) {
    if (!s.ok()) return nullptr;
    jmethodID m = s.env->GetStaticMethodID(s.cls, name, sig);
    if (s.env->ExceptionCheck()) { s.env->ExceptionClear(); return nullptr; }
    return m;
}
extern "C" int cl_upd_android_check_start(const char *url) {
    JniScope s = jni_scope();
    jmethodID m = jni_static(s, "startCheck", "(Ljava/lang/String;)V");
    if (!m) return 0;
    jstring u = s.env->NewStringUTF(url);
    s.env->CallStaticVoidMethod(s.cls, m, u);
    if (u) s.env->DeleteLocalRef(u);
    return s.env->ExceptionCheck() ? 0 : 1;
}
extern "C" int cl_upd_android_check_state() {
    JniScope s = jni_scope();
    jmethodID m = jni_static(s, "getCheckState", "()I");
    return m ? (int)s.env->CallStaticIntMethod(s.cls, m) : 3;
}
static int jni_string(JniScope &s, const char *name, char *buf, int cap) {
    jmethodID m = jni_static(s, name, "()Ljava/lang/String;");
    if (!m || cap < 2) return 0;
    jstring str = (jstring)s.env->CallStaticObjectMethod(s.cls, m);
    if (!str) { buf[0] = 0; return 0; }
    const char *utf = s.env->GetStringUTFChars(str, nullptr);
    int n = 0;
    if (utf) {
        n = (int)strlen(utf);
        if (n > cap - 1) n = cap - 1;
        memcpy(buf, utf, (size_t)n); buf[n] = 0;
        s.env->ReleaseStringUTFChars(str, utf);
    }
    s.env->DeleteLocalRef(str);
    return n;
}
extern "C" int cl_upd_android_check_json(char *buf, int cap) {
    JniScope s = jni_scope();
    return jni_string(s, "getCheckJson", buf, cap);
}
extern "C" int cl_upd_android_check_error(char *buf, int cap) {
    JniScope s = jni_scope();
    return jni_string(s, "getCheckError", buf, cap);
}
extern "C" int cl_upd_android_download_start(const char *url,
                                             const char *sha256,
                                             long long size) {
    JniScope s = jni_scope();
    jmethodID m = jni_static(s, "startDownload",
                             "(Ljava/lang/String;Ljava/lang/String;J)V");
    if (!m) return 0;
    jstring u = s.env->NewStringUTF(url);
    jstring h = s.env->NewStringUTF(sha256 ? sha256 : "");
    s.env->CallStaticVoidMethod(s.cls, m, u, h, (jlong)size);
    if (u) s.env->DeleteLocalRef(u);
    if (h) s.env->DeleteLocalRef(h);
    return s.env->ExceptionCheck() ? 0 : 1;
}
extern "C" int cl_upd_android_download_state() {
    JniScope s = jni_scope();
    jmethodID m = jni_static(s, "getDownloadState", "()I");
    return m ? (int)s.env->CallStaticIntMethod(s.cls, m) : 3;
}
extern "C" long long cl_upd_android_download_progress() {
    JniScope s = jni_scope();
    jmethodID m = jni_static(s, "getDownloadProgress", "()J");
    return m ? (long long)s.env->CallStaticLongMethod(s.cls, m) : 0;
}
extern "C" int cl_upd_android_download_error(char *buf, int cap) {
    JniScope s = jni_scope();
    return jni_string(s, "getDownloadError", buf, cap);
}
extern "C" void cl_upd_android_download_cancel() {
    JniScope s = jni_scope();
    jmethodID m = jni_static(s, "cancelDownload", "()V");
    if (m) s.env->CallStaticVoidMethod(s.cls, m);
}
extern "C" int cl_upd_android_install() {
    JniScope s = jni_scope();
    jmethodID m = jni_static(s, "installDownloaded", "()I");
    return m ? (int)s.env->CallStaticIntMethod(s.cls, m) : -1;
}

// ------------------------------------------------------- NativeActivity
static void apply_immersive(ANativeActivity *activity) {
    // Fullscreen + keep-screen-on window flags (native), plus immersive
    // sticky system-UI visibility via JNI so the nav bar also hides.
    // Every JNI step is exception-checked; failure only loses immersion.
    ANativeActivity_setWindowFlags(activity,
        AWINDOW_FLAG_FULLSCREEN | AWINDOW_FLAG_KEEP_SCREEN_ON, 0);
    if (!activity->vm || !activity->clazz) return;
    JNIEnv *env = nullptr;
    bool attached = false;
    if (activity->vm->GetEnv((void **)&env, JNI_VERSION_1_6) != JNI_OK) {
        if (activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return;
        attached = true;
    }
    auto clear_exc = [&]() {
        if (env->ExceptionCheck()) env->ExceptionClear();
    };
    jclass act_cls = env->GetObjectClass(activity->clazz);
    jmethodID get_window = act_cls ? env->GetMethodID(act_cls, "getWindow",
        "()Landroid/view/Window;") : nullptr;
    jobject window = (get_window && !env->ExceptionCheck())
        ? env->CallObjectMethod(activity->clazz, get_window) : nullptr;
    clear_exc();
    if (window) {
        jclass win_cls = env->GetObjectClass(window);
        jmethodID add_flags = win_cls ? env->GetMethodID(win_cls, "addFlags", "(I)V") : nullptr;
        if (add_flags && !env->ExceptionCheck())
            env->CallVoidMethod(window, add_flags,
                AWINDOW_FLAG_KEEP_SCREEN_ON | AWINDOW_FLAG_FULLSCREEN);
        clear_exc();
        jmethodID get_decor = win_cls ? env->GetMethodID(win_cls, "getDecorView",
            "()Landroid/view/View;") : nullptr;
        jobject decor = (get_decor && !env->ExceptionCheck())
            ? env->CallObjectMethod(window, get_decor) : nullptr;
        clear_exc();
        if (decor) {
            jclass view_cls = env->GetObjectClass(decor);
            jmethodID set_vis = view_cls ? env->GetMethodID(view_cls,
                "setSystemUiVisibility", "(I)V") : nullptr;
            // LAYOUT_STABLE|LAYOUT_HIDE_NAV|LAYOUT_FULLSCREEN|
            // HIDE_NAVIGATION|FULLSCREEN|IMMERSIVE_STICKY
            const int flags = 0x100 | 0x200 | 0x400 | 0x2 | 0x4 | 0x1000;
            if (set_vis && !env->ExceptionCheck())
                env->CallVoidMethod(decor, set_vis, flags);
            clear_exc();
            env->DeleteLocalRef(decor);
            if (view_cls) env->DeleteLocalRef(view_cls);
        }
        env->DeleteLocalRef(window);
        if (win_cls) env->DeleteLocalRef(win_cls);
    }
    if (act_cls) env->DeleteLocalRef(act_cls);
    clear_exc();
    if (attached) activity->vm->DetachCurrentThread();
}

static void *game_thread_main(void *arg) {
    ANativeActivity *activity = (ANativeActivity *)arg;
    char *argv[] = {(char *)"cidade-livre", nullptr};
    LOGI("game thread: entering main()");
    int rc = main(1, argv);
    LOGI("game thread: main() returned %d", rc);
    xex_audio_close();
    bool destroy;
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        destroy = g_app.destroy_requested;
    }
    g_app.game_done.store(true);
    if (!destroy && activity) ANativeActivity_finish(activity);
    return nullptr;
}

static void on_start(ANativeActivity *) { LOGI("onStart"); }
static void on_resume(ANativeActivity *activity) {
    LOGI("onResume");
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        g_app.resumed = true;
    }
    apply_immersive(activity);
    audio_set_paused(false);
}
static void on_pause(ANativeActivity *) {
    LOGI("onPause");
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        g_app.resumed = false;
    }
    // clear held touches so nothing sticks across the pause
    std::lock_guard<std::mutex> lk(g_input_m);
    for (auto &t : g_touch) t.active = false;
    g_cam_vx = g_cam_vy = 0;
    g_gamepad = xex_pad{};
    audio_set_paused(true);
}
static void on_stop(ANativeActivity *) { LOGI("onStop"); }
static void on_destroy(ANativeActivity *) {
    LOGI("onDestroy");
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        g_app.destroy_requested = true;
        g_app.resumed = false;
        g_app.window = nullptr;
        g_app.queue = nullptr;
    }
    // begin() wakes on destroy_requested; input synthesizes Back+Start,
    // so the engine exits main() itself. Wait briefly, then exit the
    // process so a relaunch starts from clean globals (standard for
    // NativeActivity titles; engine state is not restart-safe).
    for (int i = 0; i < 50 && !g_app.game_done.load(); i++) sleep_ms(50);
    LOGI("onDestroy: exiting process (game_done=%d)", (int)g_app.game_done.load());
    _exit(0);
}
static void on_window_focus_changed(ANativeActivity *activity, int focused) {
    LOGI("onWindowFocusChanged %d", focused);
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        g_app.focused = focused != 0;
    }
    if (focused) apply_immersive(activity);
}
static void on_native_window_created(ANativeActivity *activity, ANativeWindow *window) {
    LOGI("onNativeWindowCreated %dx%d", ANativeWindow_getWidth(window),
         ANativeWindow_getHeight(window));
    ANativeWindow_setBuffersGeometry(window, 0, 0, WINDOW_FORMAT_RGBA_8888);
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        g_app.window = window;
        g_app.win_w = ANativeWindow_getWidth(window);
        g_app.win_h = ANativeWindow_getHeight(window);
    }
    apply_immersive(activity);
}
static void on_native_window_destroyed(ANativeActivity *, ANativeWindow *window) {
    LOGI("onNativeWindowDestroyed");
    std::lock_guard<std::mutex> lk(g_app.m);
    if (g_app.window == window) g_app.window = nullptr;
    // begin() holds an acquired reference while locked, so a frame in
    // flight still posts safely; the next begin() waits for a new window.
}
static void on_native_window_resized(ANativeActivity *, ANativeWindow *window) {
    std::lock_guard<std::mutex> lk(g_app.m);
    if (g_app.window == window) {
        g_app.win_w = ANativeWindow_getWidth(window);
        g_app.win_h = ANativeWindow_getHeight(window);
    }
    LOGI("onNativeWindowResized %dx%d", g_app.win_w, g_app.win_h);
}
static void on_native_window_redraw_needed(ANativeActivity *, ANativeWindow *) {}
static void on_input_queue_created(ANativeActivity *, AInputQueue *queue) {
    LOGI("onInputQueueCreated");
    std::lock_guard<std::mutex> lk(g_app.m);
    g_app.queue = queue;
}
static void on_input_queue_destroyed(ANativeActivity *, AInputQueue *queue) {
    LOGI("onInputQueueDestroyed");
    std::lock_guard<std::mutex> lk(g_app.m);
    if (g_app.queue == queue) g_app.queue = nullptr;
    // input thread notices the change and detaches (queue stays valid
    // until this callback returns; detach happens within 100 ms poll)
}
static void on_content_rect_changed(ANativeActivity *, const ARect *) {}
static void on_configuration_changed(ANativeActivity *activity) {
    LOGI("onConfigurationChanged");
    apply_immersive(activity);
}
static void on_low_memory(ANativeActivity *) { LOGW("onLowMemory"); }
static void *on_save_instance_state(ANativeActivity *, size_t *out_size) {
    *out_size = 0;
    return nullptr;
}

extern "C" void ANativeActivity_onCreate(ANativeActivity *activity,
                                         void *saved_state, size_t saved_state_size) {
    (void)saved_state; (void)saved_state_size;
    LOGI("ANativeActivity_onCreate internal=%s external=%s",
         activity->internalDataPath ? activity->internalDataPath : "(null)",
         activity->externalDataPath ? activity->externalDataPath : "(null)");
    activity->callbacks->onStart = on_start;
    activity->callbacks->onResume = on_resume;
    activity->callbacks->onPause = on_pause;
    activity->callbacks->onStop = on_stop;
    activity->callbacks->onDestroy = on_destroy;
    activity->callbacks->onWindowFocusChanged = on_window_focus_changed;
    activity->callbacks->onNativeWindowCreated = on_native_window_created;
    activity->callbacks->onNativeWindowDestroyed = on_native_window_destroyed;
    activity->callbacks->onNativeWindowResized = on_native_window_resized;
    activity->callbacks->onNativeWindowRedrawNeeded = on_native_window_redraw_needed;
    activity->callbacks->onInputQueueCreated = on_input_queue_created;
    activity->callbacks->onInputQueueDestroyed = on_input_queue_destroyed;
    activity->callbacks->onContentRectChanged = on_content_rect_changed;
    activity->callbacks->onConfigurationChanged = on_configuration_changed;
    activity->callbacks->onLowMemory = on_low_memory;
    activity->callbacks->onSaveInstanceState = on_save_instance_state;

    // Save path contract: engine reads CIDADE_LIVRE_SAVE on ANDROID.
    if (activity->internalDataPath) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/cidade-livre-save.txt",
                 activity->internalDataPath);
        setenv("CIDADE_LIVRE_SAVE", path, 1);
        LOGI("CIDADE_LIVRE_SAVE=%s", path);
    }
    // v1.2.28 radio: pastas publicas Download/FreeCity/musicas e
    // Music/FreeCity (criadas pelo MainActivity via MediaStore; aqui
    // so tentativa direta, que funciona em Android antigo). A copia
    // interna sincronizada e a reserva lida via CIDADE_LIVRE_MUSIC.
    mkdir("/storage/emulated/0/Download/FreeCity", 0770);
    mkdir("/storage/emulated/0/Download/FreeCity/musicas", 0770);
    mkdir("/storage/emulated/0/Music/FreeCity", 0770);
    if (activity->externalDataPath) {
        char dir[512];
        snprintf(dir, sizeof(dir), "%s/musicas",
                 activity->externalDataPath);
        mkdir(dir, 0770);
        setenv("CIDADE_LIVRE_MUSIC", dir, 1);
        LOGI("CIDADE_LIVRE_MUSIC=%s (reserva; publicas: "
             "Download/FreeCity/musicas e Music/FreeCity)", dir);
    }
    apply_immersive(activity);

    bool start = false;
    {
        std::lock_guard<std::mutex> lk(g_app.m);
        g_app.activity = activity;
        if (!g_app.game_started) { g_app.game_started = true; start = true; }
    }
    if (start) {
        pthread_t th;
        if (pthread_create(&th, nullptr, input_thread_main, nullptr) == 0)
            pthread_detach(th);
        else
            LOGE("failed to start input thread");
        if (pthread_create(&th, nullptr, game_thread_main, activity) == 0)
            pthread_detach(th);
        else
            LOGE("failed to start game thread");
    }
}
