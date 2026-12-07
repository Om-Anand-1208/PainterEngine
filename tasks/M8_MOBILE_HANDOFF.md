# PainterEngine mobile-first handoff

## Review of M8A
Verified branch HEAD db9e20c, read actual report and inspected eye and overview captures. Source shows desktop executable, filesystem GLB/SPIR-V loading, SDL mouse/keyboard event handling, FIFO presentation and currentExtent-driven swapchain dimensions. M8A scene is 68 scene draw items, 28 unique meshes, 24,128 vertices, 72,498 indices; 3.18026 ms off / 3.78703 ms daylight GPU medians (1600x900 Intel; 19.1% increase). Textures and shadows 6,714,896 + 9,469,952 bytes = about 15.44 MiB allocated, excluding other resources. GCC Debug/Release/Clang Debug 56/56; CPU sanitizer 28/28; llvmpipe 28/28; seven disabled-mode captures byte-identical. Source evidence: https://github.com/Om-Anand-1208/PainterEngine/blob/db9e20c9a4aa8251a15be29657e86e468e001758/docs/M8A_REPORT.md . Eye image shows working sky and hills, but washed-out fog, flat stone, repeated trees and hard shadows. Overview reveals visible terrain edge. Visual and physical input acceptance pending; nested XWayland unresolved. These are Codex's reported tests, not independently rerun Vulkan.

## Mobile-first decisions
Do not defer Android to M12. Proposed first device tier arm64, Android 10/API29+, Vulkan 1.1 with required features verified at runtime. This is an initial target not a guarantee about hardware. First run the same renderer, then optimize based on real device data. Keep one artistic identity across civilizations; mostly baked detail, bounded shadow budget, future instancing, LOD, compression and world streaming. Original reference materials remain private. Desktop is development environment. Android is main product. Architecture benchmark study remains useful after this gate (1/8/32 colonnade vs tree); no need to postpone real APK for new assets. The next environment after initial Android smoke should be a compact connected miniature world with a classical temple, path, small settlement and nature, then mobile-oriented optimization. No final map or storyline decisions are imposed here.

## Package contents and tests
- mobile_input.hpp: deterministic two-finger controls, dead zone, bounded motion and cancellation.
- frame_stats.hpp: bounded wall intervals, median/p95/p99/budget errors; separate from GPU.
- java/PainterAssets.java: fixed APK private asset staging; host test.
- java/PainterActivity.java: SDL subclass draft, fixed scene/mode presets.
- cmake/AndroidTarget.cmake: shared native Android target, preserves desktop executable.
- patch_main.py: reviewable main.cpp diff generator; synthetic tests pass, no repo mutation.
- vulkan_capabilities.hpp and android_log.hpp: native log drafts.
- package_assets.py: explicit allowlisted shader/GLB package and SHA256 manifest.
- apk_audit.py: ARM64 ELF structural checks and alignment; not APK signature validation.
- collect_android.py: read-only ADB measurements, selected serial.
- analyze_frames.py: separate GPU and wall summary analysis; no FPS inference.
- INTEGRATION.md: concrete source-aware steps and acceptance.
- test_mobile.cpp, test_tools.py, java/PainterAssetsTest.java: standalone host tests.

Host GCC and Clang UBSan, Java host test, four Python tool tests pass. ASan binary compiled but sandbox failed to reserve shadow memory; no local ASan pass. Android SDK/NDK/ADB, SDL3/Vulkan headers and glslang unavailable here. Android Activity, cross-build, actual Vulkan logger and SDL integration not compiled here. No actual APK or mobile benchmarks included. Local log preserved, including unrelated Python startup warning and ASan failure. No remote changes.

## Reproduction
From existing repo:
```bash
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M8A-Mobile-Codex.zip
g++ -std=c++20 -O2 tasks/m8_mobile_code/test_mobile.cpp -o /tmp/painter-mobile-test
/tmp/painter-mobile-test
python3 tasks/m8_mobile_code/test_tools.py
codex "$(cat tasks/M8_MOBILE.md)"
```
Use user's Terra Extra High configuration. Report `docs/M8_MOBILE_REPORT.md`, exact build/install commands, commit, APK path/hash and test evidence. Do not merge main.
