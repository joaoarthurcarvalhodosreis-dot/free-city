# Free City — Android (v1.1.2)

NativeActivity port with a minimal Java helper since v1.1.0
(`java/com/cidadelivre/game/MainActivity.java`: GitHub update
check/download/installer via JNI; `UpdateProvider.java` serves
the downloaded APK to the system installer). No
`android_native_app_glue`. `platform.cpp` implements the
`ANativeActivity` callbacks, input-queue looper, window surface,
touch controls, AAudio output and the `xex_*` platform API directly.
The engine (`src/main.cpp` + `src/lan_net.cpp`, compiled with
`-DANDROID`) is shared with the Xbox 360 build.

## Build

```sh
android/build-apk.sh
```

First run downloads pinned tools into `../android-toolchain/`
(Temurin JDK 17 if no system Java 17+, Android cmdline-tools
11076708, NDK r27c; SDK platform 34 + build-tools 34.0.0 via
sdkmanager). Output: `android/FreeCity-1.1.2.apk`
(also copied to `~/workspace/your_files/cidade-livre-xbox360/`),
signed with a generated **debug** key in
`android-toolchain/debug.keystore` — sideload only
(`adb install -r FreeCity-1.1.2.apk`, or copy to the phone and tap;
allow "install unknown apps" for the file manager).

`ALLOW_LAN_STUB=1 android/build-apk.sh` builds a `*-STUB.apk` with a
`/tmp` LAN placeholder when `src/lan_net.cpp` is missing (platform
verification only, not a final build).

- Package `com.cidadelivre.game`, versionCode 1102 / versionName 1.1.2
- minSdk 26 (Android 8), targetSdk 34, arm64-v8a only
- Permissions: INTERNET, ACCESS_NETWORK_STATE, ACCESS_WIFI_STATE,
  WAKE_LOCK, CHANGE_WIFI_MULTICAST_STATE (LAN UDP discovery/gameplay),
  REQUEST_INSTALL_PACKAGES (v1.1.0: abrir o instalador com o APK
  novo baixado do GitHub; o jogador confirma a instalacao)

## Platform contract (engine side)

- Include path `android/include` first; headers document Android
  semantics. Frame is **linear RGBA_8888**: `pitch == window_width`,
  window at (0,0) covering the full surface,
  `xex_video_rgb(r,g,b)` = `0xAABBGGRR` (memory bytes R,G,B,A).
  If the surface stride/format prevents a direct frame, the platform
  copies (with BGRA swizzle if needed) in `xex_video_present()`.
- `CIDADE_LIVRE_SAVE` env var is set before `main()` to
  `<internal files>/cidade-livre-save.txt`.
- `xex_timebase()` = CLOCK_MONOTONIC ns, freq 1e9.
  `xex_notify()`/`xex_debug_write()` go to logcat (tag `CidadeLivre`):
  `adb logcat -s CidadeLivre`.
- Audio: AAudio float stereo; the 6-channel ring is mixed
  FL/FR + 0.5·C + 0.35·back, LFE dropped. If AAudio fails, a silent
  timed consumer keeps engine pacing identical.
- Lifecycle: game thread runs `main()`; while paused/windowless
  `xex_video_begin()` sleeps and input is zeroed (no busy-spin).
  On destroy, Back+Start is synthesized so the engine exits itself,
  then the process exits so a relaunch starts clean. Exiting in-game:
  hold **PAUSA + FPS** together (Back+Start) briefly.

## Touch controls

| Control | Maps to |
|---|---|
| Left virtual joystick (dynamic origin, lower-left) | left stick (move/steer) |
| Drag right side | right stick (camera, velocity + decay) |
| ATIRAR (hold) | RT — shoot / accelerate / heli up |
| MIRAR (hold) | LT — aim / brake-reverse / heli down |
| PULAR | A — jump / handbrake |
| ENTRAR | X — enter/exit vehicle |
| CORRER (hold) | LB — run |
| ARMA | Y — swap weapon |
| FOGUETE | B — rockets (heli) / back |
| PAUSA | Start — pause (menu) |
| FPS | Back — FPS counter |
| Top-left ^ v OK VOLTAR | D-pad up/down, A, B — menu navigation |

A physical gamepad/keyboard is merged into port 0 if connected
(sticks, triggers, buttons, hat; Android Back = B).

## LAN notes / risks

- UDP broadcast on Android needs no special permission beyond
  INTERNET, but some OEM Wi-Fi stacks filter broadcast/multicast
  unless a `WifiManager.MulticastLock` is held — that needs Java/JNI
  and is **not** done in v2.1 (permission is declared so it can be
  added). If discovery fails on a given phone/router, check AP/client
  isolation on the router first (common on guest networks) and that
  phone + Xbox are on the same subnet/band.
- Surface format is requested as RGBA_8888; stride mismatch or a
  BGRA surface falls back to a copy path (slightly slower).
- Immersive fullscreen is best-effort via window flags + JNI
  `setSystemUiVisibility`; a swipe from the edge reveals bars
  briefly (immersive sticky re-hides them).
- Debug-signed, arm64-only: 32-bit-only phones cannot install it.
