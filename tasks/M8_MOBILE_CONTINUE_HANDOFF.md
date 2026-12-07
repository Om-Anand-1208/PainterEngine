# Mobile continuation handoff

## Review at 99f5db2
The M05 runs native Vulkan 1.3.278 on Android 16 with Mali-G52 MC2, ARM64, 1600x720, 60Hz, ASTC/ETC2 available but unimplemented. APK 6,268,870 bytes. 72 short runs are already recorded. 57/57 GCC Debug/Release/Clang Debug; CPU sanitizer 29/29 and llvmpipe Vulkan 28/28, reported by Codex. No Android validation layer. The 15min run stopped at 375.74s, thermal status 0 and battery 32C, 75 complete 300-frame windows each GPU/wall, no wall threshold misses; median first/last 12 GPU window medians 14.74255/14.6507 ms, wall 16.71695/16.7177 ms. Max window p95 GPU 15.4827 and wall 18.1892 ms. These are render-return intervals and GPU timestamp spans, not display FPS, peak GPU memory or release readiness. Do not extrapolate short test performance.

| Scene (512 shadow/daylight/1600x720) | Standard GPU ms | Hybrid | Painterly |
|---|---:|---:|---:|
| Arch | 6.16 | 6.68 | 9.92 |
| M7A courtyard | 8.45 | 9.76 | 14.61 |
| Tree | 10.09 | 11.64 | 14.78 |
| Valley | 14.98 | 16.07 | 38.94 |

The M7A "temple" benchmark is not the new Greek model. Standard should be default budget mobile; painterly valley exceeds 33.33ms 30fps budget. Preserve ordinary mip default. Target sustained 30fps and GPU p95 <20–25ms advisory, not guaranteed; first priority is reliable interaction/lifecycle. Actual M8A art pending.

## Exploration design
The user requests an unclothed sample body and controls with first-/third-person perspective toggle. Use smooth featureless adult clay mannequin, non-sexual, no explicit anatomy or clothing layers, no character identity. Generated asset has 1,998 vertices, 3,904 triangles, one draw, one tiny 2x2 texture, y-up, 1.78m height and -Z forward. See [actual CPU preview](mobile_next_evidence/mannequin-preview.png). Geometry consists of overlapping ellipsoids, not welded or rigged. Avoid treating this as final game art. Left fixed joystick, right swipe look, RUN hold, RESET, FPS/TPS tap; crosshair in FPS. Default TPS, body hidden in first-person camera view; preserve world state when switching. No combat. Ground and obstacles are provisional authored controls. Stage in app-private storage. Opt-in mode preserves existing benchmarks. Use supplied tests and code; integration details in [INTEGRATION.md](mobile_next_code/INTEGRATION.md).

## Run locally
```sh
cd tasks/mobile_next_code
g++ -std=c++20 -O2 -Wall -Wextra test_explore.cpp -o /tmp/painter-explore && /tmp/painter-explore
python3 mannequin.py --output /tmp/mannequin.glb
python3 test_soak.py
python3 test_patch.py
python3 patch_recovery.py --project ../.. --output /tmp/painter-recovery.diff
```
Run preview optionally with existing NumPy/Pillow, `python3 preview.py /tmp/mannequin.glb /tmp/mannequin.png`. No GPU claim. Apply typed-result diff only after reviewing it. `HudPipeline.hpp` and `player_asset.hpp` need real engine integration and compilation. Tests use explicit runtime checks in C++ even Release. See [local test log](mobile_next_evidence/host-tests.log).

## User commands
```sh
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
unzip -n ~/Downloads/PainterEngine-M8-Mobile-Explore-Codex.zip
codex "$(cat tasks/M8_MOBILE_CONTINUE.md)"
```
If working tree dirty, don't discard changes. Reuse approved SDL/NDK/JDK dependencies and existing offline APK scripts. Ask for device access approval; avoid personal data, root, disabling thermal safety or unrelated apps. Preserve signing key outside repo.

## Report template
- Commit/base, exact APK and source hashes, toolchain, device capabilities without unique IDs.
- Recovery cases: acquisition/present/real surface loss, PID and generation preserved, before/after camera pose and resume latency, retries, errors, no background rendering. Actual physical review separate.
- Exploration: actual screenshots FPS/TPS, both orientations, simultaneous fingers, collision/reset, no clipping, HUD disabled historical identity; actor geometry and GPU cost. Static versus animated explicitly state.
- Regression tables (actual counts), SPIR-V, apk audit, Linux lifecycle, Android validation status.
- Soak: new uninterrupted 900s or partial; duration, reasons, samples, thermal and PSS maxima, window medians and p95 ranges, missed thresholds. Give standalone reproduction command. Do not pool p95 or treat render-return interval as display FPS.
- Open issues and human approval; no M8B. Commit and push existing branch.
