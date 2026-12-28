/*
 * Android semantics for the xexkit input API.
 *
 * Port 0 is the on-screen touch controls (see android/platform.cpp):
 *   - left virtual joystick (dynamic origin, lower-left) -> lx/ly
 *     (ly up = positive, Xbox convention);
 *   - drag on the right side (outside buttons) -> rx/ry camera velocity
 *     (decays when the finger stops/lifts);
 *   - on-screen buttons -> XEX_PAD_* bits and triggers:
 *       ATIRAR = right_trigger, MIRAR = left_trigger, ENTRAR = X,
 *       PULAR = A, CORRER = LB, ARMA = Y, FOGUETE = B,
 *       PAUSA = START, FPS = BACK,
 *       menu cluster (top-left): ^ = UP, v = DOWN, OK = A, VOLTAR = B.
 * A physical gamepad / keyboard, if present, is merged into port 0 too.
 * While the app is paused the state is zeroed. Ports 1-3 are always
 * disconnected (-1, zeroed).
 */
#ifndef XEX_INPUT_H
#define XEX_INPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* XINPUT_GAMEPAD_* button bits (same values as Xbox/host). */
#define XEX_PAD_UP     0x0001
#define XEX_PAD_DOWN   0x0002
#define XEX_PAD_LEFT   0x0004
#define XEX_PAD_RIGHT  0x0008
#define XEX_PAD_START  0x0010
#define XEX_PAD_BACK   0x0020
#define XEX_PAD_LTHUMB 0x0040
#define XEX_PAD_RTHUMB 0x0080
#define XEX_PAD_LB     0x0100
#define XEX_PAD_RB     0x0200
#define XEX_PAD_A      0x1000
#define XEX_PAD_B      0x2000
#define XEX_PAD_X      0x4000
#define XEX_PAD_Y      0x8000

typedef struct {
    uint16_t buttons;
    uint8_t left_trigger, right_trigger;
    int16_t lx, ly, rx, ry;
} xex_pad;

/* Reads controller `port` (0-3). Port 0 (touch) returns 0; other ports
 * return -1 with the state zeroed. */
int xex_input_get(int port, xex_pad *pad);

#ifdef __cplusplus
}
#endif

#endif
