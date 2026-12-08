# PainterEngine M8Q recovery handoff

Verified GitHub branch HEAD 7d72c2321fab1d5f3ad5d548f1d0189b69512165.
Report: https://github.com/Om-Anand-1208/PainterEngine/blob/7d72c23/docs/M8Q_REPORT.md
Reviewed Swapchain.cpp/.hpp, Renderer.cpp/.hpp, main.cpp, Depth.hpp/.cpp,
Vulkan.hpp, ShadowPass.hpp, recovery.hpp and scaled_target.hpp.

## Results
Final APK b99732fc5e796b23f920533157640d5e5b9ab4e55c8cbebdcb248dbbc06d6183
completed 900.52 s mixed settings, mostly Ultra/60 after ~27 s. Battery
28–29 C, thermal status 0, GPU median-of-window-medians 15.501 ms,
65 display timing windows median-of-medians 16.644 ms, largest interval
33.380 ms. Not 900 s at Medium/30; not every frame 60 FPS. Small pool only.
The separate final Medium/30 test lasted 60.41 s. 63/63 each GCC/Clang,
33/33 CPU sanitizer and 30/30 llvmpipe reported.

Short 60-FPS GPU medians on preceding APK, single run each:
| Preset | Pool ms | Valley ms |
|---|---:|---:|
| Low | 7.926 | 15.338 |
| Medium | 14.184 | 15.229 |
| High | 15.415 | 15.488 |
| Ultra | 15.417 | 16.028 |
Low vs Ultra pool reduction 48.6%, but effects and shadow resolution also
change. Matched 65/80/100 scale-only pool 10.095/14.203/15.124 ms;
valley 15.415/15.207/15.556 ms. No meaningful valley gain established.
Do not infer actual GPU shader costs or world-scale performance from
near-refresh timestamp spans. Future optimization needs geometry, LOD,
vegetation and bandwidth profiling, not resolution alone.

## Problem and design
Renderer::setShadowSize drains and destroys swapchain before replacement
render configuration exists. setScale sets recreate; draw destroys old WSI
before allocation. main mutates app state before actual draw-time success.
Vulkan oldSwapchain is retired even on failure. Keep WSI persistent for
quality changes and replace borrowed-view rendering resources atomically.
Candidate shadow owns layout; scene bundle created with selected shadow.
Old render bundle destroyed before old shadow; no option/save mutation
on allocation failure. True resize/loss separate. See INTEGRATION.md.

## Local evidence
GCC optimized and Clang UBSan standalone tests passed 17 simulated allocation
failures, drain failure, empty candidate and successful replacement. Python
validator/anchor tests passed. No real Vulkan or Android runs here. Patch
generator has not been executed against full pinned files in this sandbox.
It is a reviewable draft, not a completed production fix. No remote writes.

## Execute
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M8Q-Recovery-Codex.zip
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tasks/m8q_recovery_code/test_transaction.cpp -o /tmp/m8q-recovery
/tmp/m8q-recovery
python3 tasks/m8q_recovery_code/test_tools.py
python3 tasks/m8q_recovery_code/prepare_patch.py --repo . --output /tmp/m8q-recovery.patch
git apply --check /tmp/m8q-recovery.patch
codex "$(cat tasks/M8Q_RECOVERY.md)"
```
The diff generator only reads source and writes /tmp output. Codex should
inspect and adapt it; do not blindly apply. If HEAD moved, manually rebase
rather than bypassing hashes. No new software required for standalone tests.

After integration:
```bash
cmake --build build/debug -j 4
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
git log -1 --oneline
cat docs/M8Q_RECOVERY_REPORT.md
```

## Sustained test, only after final build and tool review
```bash
ADB="$HOME/Android/Sdk/platform-tools/adb"
python3 tools/mobile/soak_android.py --adb "$ADB" \
 --output "$HOME/Downloads/PainterEngine-M8QR-valley-$(date +%Y%m%d-%H%M%S)" \
 --seconds 900 --scene valley --style anime --effects clouds \
 --quality medium --fps-cap 30 --explore on \
 --apk "$HOME/Downloads/PainterEngine-Mobile-Explore-debug.apk"
```
Check that current tool accepts these flags and scene; leave settings unchanged,
stop on discomfort or harness threshold. APK hash must match. Pool alternate:
scene pool, effects all, unique output directory. Do not repeat all old runs.

## Next
Close static quality gate, then M8C Desert Ruins: focus on art direction,
ornamented sandstone, waterfalls, flowers, layered mountains and detailed
baked materials; reference video private. Avoid endless optimization of a
670-triangle pool. Future asset pipeline research: meshoptimizer, ASTC,
KTX2, LOD, instancing and native streaming. Adaptive remains experimental
and disabled until evidence supports enabling it.
