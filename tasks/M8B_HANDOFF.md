# Combined M8B handoff

## Goal and current status
The user corrected the previous design: finger zoom means a real two-finger pinch, not a cycle button. First person is now the only intended player view, reducing body animation and camera complexity. Preserve the mannequin as a historical original/NPC candidate but exclude it from active loading and APK. Existing first-person mode already omitted avatar draws, so no promised speedup. Mobile is primary, Linux is development/testing. User uses GPT-6.1 Terra Extra High; give Codex coherent implementation autonomy, code and tests, not merely preparatory fixtures.

Verified baseline: `a53a8cb` from prior repo audit; jump, run, reset and both former perspectives worked on M05. Reported 59 Linux tests; prior completed 900.1s soak, battery max 33°C and thermal status 0, **not new jump/FPS build**. Earlier valley GPU standard 14.98ms, hybrid 16.07ms, painterly 38.94ms at 1600×720, 512 shadows/daylight. Times are short GPU timestamp spans, not FPS. Keep standard path, offline baked art. The Android environment already uses existing Vulkan/SDL3 renderer and offline APK scripts. No new packages requested.

## Gesture design
| Gesture | Effect |
| --- | --- |
| joystick | walk |
| one unclaimed camera finger | look |
| two unclaimed camera fingers spread/close | continuous optical 1–3× zoom |
| run / jump | retain separate ownership |
| reset | spawn and 1× |

A two-finger gesture is restricted to the free camera area (right portion) so movement fingers cannot be captured. Pending look is dropped on pinch start and handoff; reset/cancel clear inputs. Passive zoom readout, no button. Same eye and position, 52° at 1×, ~27.4° at 2×, ~18.5° at 3×. Projection scale, not camera displacement or framebuffer crop. GPU cost can change with framing. Future usability may expand gesture zone after physical review.

## Environment study
![CPU control (top) and M8B effects (bottom)](m8b_evidence/preview/comparison.png)

Actual generated geometry in an independent CPU renderer. 9 draw items, 670 triangles per pass, 12×12m deck. Opaque water two triangles, original tiled materials and reusable pillars/arch. It is only a diagnostic pool scene inspired by reference Pool Maze architecture. Not final anime graphics; bare composition, no real reflections, no shadowing, no mips, no fwidth approximation in CPU preview. CPU animation example changes 73,309 of 360,000 pixels between phase 0 and 0.2, not GPU evidence. Proposed palette reduces fog density and warms stone while retaining cool shadows. New effects must be opt-in so old rendering evidence remains meaningful.

## Package contents and execution
- `m8b_code/explore.hpp`, `hud.hpp`, `test_fps.cpp`: implemented controller and HUD; standalone GCC Release-style and Clang UBSan pass. `patch_fps.py` is a pinned source patch generator with no writes by default.
- `effects.hpp`, `water.glsl`, `clouds.glsl`, `patch_effects.py`, `patch_m8b_host.py`: complete small effects math and GLSL helpers, candidate integration patches. GCC and UBSan effects tests pass. Shader transformation helper tested with inspected anchor fixtures; shader compilation and full native integration unverified.
- `generate_pool.py`, `mesh_v6.py`, `kit_m7a.py`: runnable original GLB generator, deterministic/winding checks pass. `pool_preview.py`, `cpu_preview.py`: actual local rendering. Generated GLB and captures included. `benchmark_m8b.py`: ADB targeted 7-case benchmark runner, parser tested, not run on phone.
- `m8b_evidence/local-tests.log`, `pool-test.log`, `generated/pool-metadata.json`, preview images. No external art or private reference videos included.

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
unzip -n ~/Downloads/PainterEngine-M8B-Pinch-Environment-Codex.zip
g++ -std=c++20 -O2 -DNDEBUG tasks/m8b_code/test_fps.cpp -o /tmp/painter-pinch-test && /tmp/painter-pinch-test
g++ -std=c++20 -O2 -DNDEBUG tasks/m8b_code/test_effects.cpp -o /tmp/painter-effects-test && /tmp/painter-effects-test
python3 tasks/m8b_code/test_tools.py
codex "$(cat tasks/M8B.md)"
```
After implementation (not current CLI):
```bash
adb shell am force-stop org.painterengine.mobile
adb shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene pool --es painter_run interactive --es painter_explore on --es painter_effects all --es painter_daylight_style anime
python3 tasks/m8b_code/benchmark_m8b.py --adb "$HOME/Android/Sdk/platform-tools/adb" --output "$HOME/Downloads/PainterEngine-m8b-benchmark"
```
The APK must first be built/signed/installed on the authorized M05. For the new thermal test use the updated soak harness, which Codex must provide and test. The earlier commands are proposed integration interfaces. Do not start concurrent Codex processes editing the same tree. No remote mutation by ChatGPT; Codex handles commits.

## Scope and risks
The supplied code is tested standalone and locally rendered, but sandbox has no native Vulkan/SDL3 shader toolchain/ADB. Full source patches and GLSL remain uncompiled. Review anchors against actual branch. Do not automatically apply previous button-zoom task. Use explicit fail-closed behavior, retain old defaults, update old device scripts, confirm actual frame uniform layout, and compare baseline images. Initial water is opaque, no swimming or reflections; clouds not volumetric; current geometry sparse. Do not claim visual acceptance or sustained mobile performance. M8C later expands the connected classical environment; mobile LOD/streaming remain later work.
