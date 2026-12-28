/*
 * Android semantics for the xexkit audio API.
 *
 * Same ring contract as Xbox: the title fills 6-channel frames
 * (256 samples @ 48 kHz, channel after channel: FL, FR, C, LFE, BL, BR)
 * ahead into a ring; a consumer takes the oldest frame every 5.33 ms.
 * On Android the consumer is an AAudio output stream (float, stereo):
 * FL/FR are passed through, centre is mixed into both sides at 0.5,
 * back channels at 0.35, LFE dropped. If AAudio cannot open (or the
 * stream errors), the ring is consumed silently on a timer so the
 * engine's pacing/underrun logic behaves the same.
 */
#ifndef XEX_AUDIO_H
#define XEX_AUDIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define XEX_AUDIO_RATE           48000
#define XEX_AUDIO_FRAME_SAMPLES  256
#define XEX_AUDIO_CHANNELS       6
#define XEX_AUDIO_RING_FRAMES    16

/* Opens the AAudio stream (or the silent consumer). 0 on success. */
int xex_audio_open(void);

/* Frames queued and not yet taken by the consumer. */
unsigned xex_audio_queued(void);

/* The next frame to fill (6 x 256 floats, channel after channel), or
 * NULL when the ring is full. Call xex_audio_queue() once filled. */
float *xex_audio_next(void);
void xex_audio_queue(void);

/* Consumer callbacks so far (one per 5.33 ms frame). */
unsigned xex_audio_callbacks(void);

/* Frames played as silence because the ring was empty. */
unsigned xex_audio_underruns(void);

/* Closes the stream (also done at exit). */
void xex_audio_close(void);

#ifdef __cplusplus
}
#endif

#endif
