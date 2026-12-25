# CS16-Client + Sakura (internal port)

Counter-Strike 1.6 client ([FWGS/cs16-client](https://github.com/FWGS/cs16-client)) with Sakura compiled **into** the client shared library. No injector, Detours, or separate cheat DLL.

Engine interaction uses normal client exports (`HUD_Init`, `CL_CreateMove`, `HUD_Redraw`, studio hooks, etc.) behind `SAKURA_INTERNAL`.

## Layout

| Path | Role |
|------|------|
| `cs16-client/` | Game client; Sakura under `cl_dll/sakura/` |
| `xash3d-fwgs/` | Xash3D FWGS engine for local runs |
| `sakura/` | Upstream Sakura tree (reference) |
| `game-data/` | Local Xash run dir + CS data (**gitignored**) |

## Build (desktop Linux / Windows)

Requires C++17, CMake, OpenGL, SDL2.

```bash
cd cs16-client
cmake -S . -B build \
  -DBUILD_SERVER=OFF \
  -DBUILD_MAINUI=OFF \
  -DBUILD_SAKURA=ON
cmake --build build -j"$(nproc)"
```

Output: `build/cl_dll/client_*.so` (Linux) or `client.dll` (Windows).

Disable with `-DBUILD_SAKURA=OFF`.

### Windows notes

- CMake links OpenGL (`opengl32` fallback) and SDL2 when found.
- `platform.h` / `sakura_gl.h` use real Win32 headers (no fake `DWORD`).
- BASS and Steam SID spoof stay stubbed.

## Run (Xash3D FWGS)

1. Build or download [Xash3D FWGS](https://github.com/FWGS/xash3d-fwgs).
2. Place owned `valve` / `cstrike` game data next to the engine.
3. Install `client_*.so` into the cstrike client library path.

Example local session:

```bash
./xash3d -game cstrike -windowed -width 1280 -height 720 -ref gl \
  +maxplayers 8 +map de_dust2 +sv_cheats 1
```

## Menu

- **Desktop:** toggle with **F11** (rebindable in Misc).
- While open: ImGui cursor, SDL relative mouse/grab released, look/attack blocked.
- **Android:** tap the on-screen **Sakura** button (ImGui + engine touch), or press **F11 / Insert / F10** on an external keyboard (`sakura_menu` console command / binds). Some devices swallow F11; Insert or the on-screen button is the reliable path.

## Feature status

| Area | Status |
|------|--------|
| Studio hitboxes → ESP / aim / chams | Wired (`HookStudioFunctions`, portable studio wrappers) |
| Usermsg | Chains to stock HUD handlers |
| Fakelag / perfect silent / speed | Optional `Sakura_CL_SendPacket` / `Sakura_CL_SpeedScale` (Xash CL_Move) |
| No-smoke / sky / sound ESP | Client-side ports (no `glBegin` detour / inject) |
| ESP WorldToScreen | TriAPI writes 3 floats; wrapper uses a local `float[3]` |
| BASS audio | Stubbed |
| Steam SID spoof | Stubbed |
| Snapshot hide | No-op on Xash |

## Android (two-APK model)

FWGS ships **engine APK** (`su.xash.engine`) + **game APK** (`su.xash.cs16client`). Sakura lives in `libclient_android_arm64.so`.

### Native arm64-v8a (NDK)

```bash
export ANDROID_NDK=/path/to/ndk
cmake -S cs16-client -B build-android-arm64 \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-21 \
  -DANDROID_STL=c++_shared \
  -DBUILD_CLIENT=ON -DBUILD_SERVER=OFF -DBUILD_MAINUI=OFF \
  -DBUILD_SAKURA=ON -DXASH_64BIT=ON
cmake --build build-android-arm64 -j"$(nproc)"
```

Output: `build-android-arm64/cl_dll/libclient_android_arm64.so`.

Verify symbols:

```bash
llvm-nm -D --defined-only libclient_android_arm64.so | grep Sakura_
```

Expect `Sakura_CL_SendPacket`, `Sakura_CL_SpeedScale`, `Sakura_Init`, HUD hooks, etc.

Android client does **not** link desktop `libGL` / `libSDL2` (engine owns those). Prefer `+r_refdll gl4es` (or NanoGL/GLES1) so ImGui OpenGL2 fixed-pipeline works. GLES stubs in `sakura/source/compat/sakura_gl.h` allow NDK compile without GL4ES headers.

### APKs

```bash
# Engine
cd xash3d-fwgs/android && ./gradlew assembleDebug

# Game (Sakura via BUILD_SAKURA default ON in CMake)
cd cs16-client/android && ./gradlew :app:assembleGitDebug
```

Focus ABI: **arm64-v8a**. No emulator required for this tree’s CI-style check—NDK compile + `nm`/`readelf` is the gate.

### Android input (engine APK)

`XashActivity` calls `View.requestUnbufferedDispatch` (API 30+) for keyboard, mouse, touchscreen, stylus, and touchpad on `onCreate`, `onResume`, and window focus. That is the Android gaming path for low-latency / unbuffered HID into SDL — re-applied whenever the activity resumes or regains focus.

### GLES / ImGui notes

After ImGui draws, Sakura calls Xash `GL_CleanUpTextureUnits` so the engine’s `GL_Bind` cache cannot serve a stale font-atlas bind as world/HUD textures (the classic “tiling” corruption on GLES). Player list / HNS also sync from HUD `g_PlayerExtraInfo` + `pfnGetPlayerInfo` every frame; unbound HNS keys default to active.

**Always-on ESP overlays on Android** are enabled by default (`visual_android_imgui 1`). They use the same ImGui fullscreen path as desktop, with the GLES scrub. If a device still tiles, set `visual_android_imgui 0` (Visuals tab checkbox) to fall back to menu-only ImGui. Prefer `+r_refdll gl4es`.

Snaplines / viewmodel hitboxes use ImGui WorldToScreen on GLES (immediate-mode `glBegin` is stubbed). Chams tint uses studio `rendercolor` + glow shell (no `glColor4f` Detour).

### Device checklist (manual soak)

1. Launch with `+r_refdll gl4es`, join a listen/local game with bots.
2. Menu closed: ESP boxes/names/health visible; no world tiling / hall-of-mirrors.
3. Toggle menu via on-screen **Sakura** button and Insert; touch UI responds.
4. Enable rage **or** legit: aim works on **Glock (17)**, **MP5 (19)**, and **AK-47 (28)**. Use Legit → **Copy settings to all guns** if only one weapon was configured.
5. HNS (bhop/strafe) works with unbound keys.
6. After first scoreboard/snapshot, TAB and player updates still move (no freeze).
7. If tiling returns: `visual_android_imgui 0` and report device/GPU.

## Smokes / tests

```bash
bash cs16-client/cl_dll/sakura/tests/run_smokes.sh
```

Includes: `sakura_gl` desktop+GLES compile, hitbox deque, usermsg chain, `Sakura_CL_*` C linkage, team/hitbox/weapon resolve, sendpacket reset, optional SDL menu-mouse.

## License / upstream

cs16-client and xash3d-fwgs remain under their upstream licenses. In-tree Sakura follows upstream Sakura terms. Technical port for local/research use with your own game data.
