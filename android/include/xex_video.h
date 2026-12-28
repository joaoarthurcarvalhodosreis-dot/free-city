/*
 * Android semantics for the xexkit video API (Cidade Livre, NativeActivity).
 *
 * Unlike the Xbox 360 tiled front buffer, the Android frame is LINEAR:
 *   - pixels points at an RGBA_8888 ANativeWindow buffer, row-major;
 *   - pitch == window_width (pixels per row, no padding is exposed);
 *   - window_x == window_y == 0, window covers the full surface.
 * Memory byte order per pixel is R,G,B,A, so on little-endian ARM64 the
 * uint32 word is 0xAABBGGRR. xex_video_rgb() below returns exactly that.
 * The engine must use its ANDROID linear blit path (index y*pitch + x),
 * NOT xex_video_tiled_index (kept only so shared code still compiles;
 * on Android it is an identity/linear index and must not be relied on
 * for tiling).
 *
 * xex_video_begin() locks the window surface (waiting/sleeping while the
 * app is paused or has no window, so the game loop does not busy-spin)
 * and returns the frame; when no window is available it returns a dummy
 * off-screen frame of the last known size. xex_video_present() draws the
 * touch-control overlay on top of the engine's blit, then unlocks/posts.
 * Present with no locked window is a no-op.
 */
#ifndef XEX_VIDEO_H
#define XEX_VIDEO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* Linear RGBA_8888 surface (see header comment). */
    uint32_t *pixels;
    /* Pixels per row == window_width on Android. */
    int pitch;
    /* Always 0,0 on Android; window is the full surface. */
    int window_x, window_y, window_width, window_height;
} xex_frame;

/* Waits for the NativeActivity window (bounded) and prepares the surface.
 * Returns 0 on success, -1 on failure (see xex_video_error). Safe to call
 * before the window exists: begin()/present() handle the no-window case. */
int xex_video_init(void);

/* Ignored on Android (kept for source compatibility with the Xbox build,
 * where 0 selects the kernel surface). */
extern int xex_video_native;
extern int xex_video_force_width;
extern int xex_video_force_height;
const char *xex_video_error(void);

/* Locks the surface and returns the linear frame. Sleeps while paused /
 * windowless instead of busy-spinning; returns a dummy frame then. */
xex_frame xex_video_begin(void);

/* Draws the touch overlay and posts the frame. No-op if begin() returned
 * the dummy frame. */
void xex_video_present(void);

/* Optional trace hook (diagnostics); routed to logcat if set. */
extern void (*xex_video_trace)(const char *fmt, ...);

/* Diagnostics: no-ops on Android (no display-controller registers). */
void xex_video_dump_registers(const char *label);
uint32_t xex_video_read_register(uint32_t offset);
void xex_video_write_register(uint32_t offset, uint32_t value);
void xex_video_dump_lut(void);
extern int xex_video_scaler_via_kernel;

/* Always 0 on Android (no Xbox Guide surface). */
int xex_video_guide_visible(void);

/* Releases the surface (also done at exit). */
void xex_video_shutdown(void);

/* Linear index on Android (NOT the Xbox tiled layout). Provided only so
 * shared code compiles; the ANDROID blit path should index directly. */
static inline int xex_video_tiled_index(int x, int y, int pitch)
{
    return y * pitch + x;
}

/* Android RGBA_8888 word: memory bytes R,G,B,A => 0xAABBGGRR (LE). */
static inline uint32_t xex_video_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return 0xff000000u | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
}

#ifdef __cplusplus
}
#endif

#endif
