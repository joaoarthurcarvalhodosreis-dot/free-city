/*
 * Android semantics for the xexkit runtime helpers.
 *
 *   - xex_debug_write / xex_notify: logcat (tag "CidadeLivre").
 *   - xex_mount_devices / xex_mount / xex_unmount: no-ops (no Xbox
 *     devices); the save file path is handed to the engine through the
 *     CIDADE_LIVRE_SAVE environment variable, set by the platform layer
 *     to <internal files dir>/cidade-livre-save.txt before main() runs.
 *   - xex_kernel_path: copies the path unchanged.
 *   - xex_timebase: CLOCK_MONOTONIC in nanoseconds;
 *     xex_timebase_freq: 1e9.
 *   - xex_sleep_ms: nanosleep.
 */
#ifndef XEX_RUNTIME_H
#define XEX_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void xex_debug_write(const void *buf, size_t len);
void xex_mount_devices(void);
int xex_mount(const char *name, const char *device);
int xex_unmount(const char *name);
int xex_kernel_path(const char *path, char *out, size_t size);
void xex_notify(const char *text);
void xex_sleep_ms(unsigned ms);
uint64_t xex_timebase(void);
uint64_t xex_timebase_freq(void);

#ifdef __cplusplus
}
#endif

#endif
