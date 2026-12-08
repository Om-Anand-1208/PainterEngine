# PainterEngine — M8Q handoff

Verified HEAD d3364adecb0a59b9db369eeda74d2a3fd4fa3d74 on m7b-cutout-foliage. Read https://github.com/Om-Anand-1208/PainterEngine/blob/d3364ad/docs/M8B_REPORT.md and actual pool on/off screenshots. M8B implemented experimentally: 62/62 GCC Debug/Release and Clang; CPU sanitizer 33/33; llvmpipe 29/29. Physical pinch, latest APK 900s soak, visual approval pending. Pool remains an early sparse technical study, not reference quality. M05 1600×720, 60 Hz. Pool anime GPU medians off 14.877, clouds 14.595, water 14.823, both 15.005 ms. Valley off 14.896, clouds 15.089 ms. Corresponding wall medians 16.660, 16.677, 16.652, 16.676, 16.696, 16.658 ms. These are median-of-three medians, NOT actual presentation FPS. Near-refresh clustering and small negative deltas make isolated shader cost unclear. Do not extrapolate to the whole world.

Next: native quality presets and resolution scaling, settings and performance overlay, optional adaptive resolution. At native M05 dimensions Low 1040×468 (42.25% pixels), Medium 1280×576 (64%), High/Ultra 1600×720. Low disables optional water animation/clouds; anime palette preserved. Medium uses 512 shadows, high 1024, ultra 2048. All standard shader. No implemented LOD, compression or geometry density scaling claimed. Native HUD regardless of internal resolution. 30 FPS = 33.333 ms frame interval. Planning target stable 30, optional 60. Research links SOURCES.md and architecture INTEGRATION.md. Preserve direct path at 100% without preset, no unnecessary blit + load. Separate scene+shadow+composite timestamps, CPU waits, actual presentation when supported. Native monotonic cap initial path; research Swappy or Android timing extensions before adopting. Dynamic adaptation off by default. Tests run locally: GCC release with -Werror, Clang UBSan, Python synthetic tool tests, all passed. Vulkan headers/glslang/Android device absent here; new Vulkan helpers and GLSL are uncompiled drafts, no local APK or GPU speedup claims. No remote modifications. Menu adapter not tested against real HUD, glyph and capacity adjustments mandatory. No third-party code imported. See M8Q.md for acceptance.

Commands:
```
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
unzip -n ~/Downloads/PainterEngine-M8Q-Quality-Codex.zip
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tasks/m8q_code/test_quality.cpp -o /tmp/m8q-test
/tmp/m8q-test
python3 tasks/m8q_code/test_tools.py
adb devices -l
codex "$(cat tasks/M8Q.md)"
```

Use GPT-6.1 Terra Extra High in Codex. Do not reset dirty tree, merge main, or start M8C. No new dependencies without approval. Preserve first-person pinch/controls, safety and lifecycle; all actual hardware evidence sanitized. Finish M8Q then M8C: small detailed desert ruins inspired by newest video, architecture, flowers, waterfall and landscape, not a generic pool. M8D asset optimizations follow; research native asset format with ASTC/ETC2 and meshoptimizer after baseline.
