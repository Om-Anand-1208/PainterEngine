# M4-R recovery report

**Gate result — incomplete.** Automated regression and the implemented offscreen checks pass. Several mandatory checks remain unverified, including original-arch per-block GPU readback and comprehensive profile/failure testing. M3 automated acceptance is also incomplete pending the cases listed below. M5 has not been started.

## Baseline and environment

There is no Git repository or source revision in this directory. Existing source, assets and evidence were retained. On 6 December 2026, the baseline passed 12/12 tests using SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure. The retained baseline log is /tmp/painter-m4r-baseline.log.

Fedora 45, GCC 16.2.1, Clang 23.1.6, CMake 4.3, Ninja 1.13.2, SDL 3.4.22, Vulkan loader 1.4.363 and libpng 1.6.59 were used. Hardware runs selected Intel Iris Xe, Mesa 26.2.8. Software runs explicitly selected llvmpipe, Mesa 26.2.8. Presentation used an sRGB swapchain and D32 depth. The offscreen diagnostic uses R8G8B8A8_SRGB and the selected depth format.

## M3 acceptance inventory

| Criterion | Result and evidence |
| --- | --- |
| Built-in and imported scene, mesh reuse, local bounds | Pass for the fixtures in glb_fixture, scene_math and glb_synthetic. |
| Decoded attributes and transforms | glb_numerical checks all vertices of an independent triangle, u8/u16 normalized UV/colour, index widths, nonindexed and default attributes, matrix/TRS, nested rotation/scale, tints, transformed bounds and tilted normals. Distinct primitive data and all instance IDs are checked in glb_synthetic. |
| CPU packing and invalid ID | glb_fixture checks two packed mesh ranges and rejects an invalid ID. Aggregate-overflow behavior has not been forced with near-limit allocations. |
| Malformed input | glb_rejections and glb_work_cap cover invalid headers, truncation, bounds, alignment, semantic types, non-finite values, topology, hierarchy, unsupported features, and expanded instance/index work. Some individual count-limit tests can fail at earlier buffer-bound checks, and duplicate attribute JSON and all requested extreme cases are not independently verified. |
| Sanitizers and mutations | Clang ASan/UBSan passed 9/9 CPU tests. A bounded mutation test used seed 19763, 150 cases in 1.86 seconds and a five-second per-case timeout. It is not exhaustive. [Log](evidence/m4r/cpu-sanitizers.txt) |
| Physical input | **Not tested.** The user explicitly reported this. SDL event injection passed separately. |

The checked accessor ranges are validated before cgltf's validator and decoder reads. The recovery added no new importer allocation strategy. Remaining unforced overflow and malformed cases keep the M3 automated gate incomplete.

## Depth and draw order

The offscreen gpu_readback test uses the production mesh upload, camera descriptor, graphics pipeline and depth attachment. It copies R8G8B8A8_SRGB to a host-visible buffer, waits on a fence and invalidates noncoherent memory before inspection. A same-layout copy hazard in the first diagnostic attempt was fixed by explicitly transitioning from colour-attachment to transfer-source layout. That initial attempt also used culled quad winding. Neither initial run is counted as a pass.

- Two overlapping full-screen quads at distinct depths produced identical images in both orders and repeated runs. The near red surface read (224, 0, 0, 255) under production orientation shading.
- Two coplanar quads produced red or green according to order, with all 256 control pixels changing. Both orders repeated identically. Depth comparison remains LESS.
- Original 960 × 600 XWayland captures differed at 403 UV-chart pixels and 401 stone-chart pixels. Binary masks are [UV](evidence/m4r/uv-order-diff.png) and [stone](evidence/m4r/stipple-order-diff.png).
- A CPU ray/box reconstruction using the imported block transforms and the engine's fixed camera found the two nearest block intersections tied within 1e-5 at all 403 UV difference pixels. For pixel (444,170), the nearest two blocks both intersected their local +Z face at the same ray distance. The script is tests/m4r_analyze_ties.py.
- A separate diagnostic GLB staggered block Z positions by 0.025 per node. Normal/reversed screenshots then differed by one pixel for each texture. The original assets were not modified. The staggered captures are screenshot evidence, not GPU per-block ID readback.

Coplanar overlap is strongly supported by the control and CPU projection. The original arch's changed pixels have not been verified with per-block GPU IDs, and the single remaining staggered pixel has not been isolated. The requested root-cause acceptance is therefore pending.

## GPU texture readback

The diagnostic uses the production texture uploader, sampler objects, descriptors, vertex shader and colour calculation. A fragment specialization disables orientation shading or selects explicit LOD for tests. Production defaults retain orientation shading and implicit LOD. Samples use a two-byte tolerance except the mip interpolation case, which uses three bytes.

| Check | Coordinates | Expected RGBA | Intel actual RGBA |
| --- | --- | --- | --- |
| Production shading, red/green/blue/white quadrants | (4,4), (12,4), (4,12), (12,12) | (224,0,0,255), (0,224,0,255), (0,0,224,255), (224,224,224,255) | Exact matches |
| Imported UV PNG, unlit quadrants | Same four coordinates | (240,50,40,255), (45,205,80,255), (35,95,235,255), (245,210,55,255) | Exact matches |
| White × linear 0.5 | (8,8) | (188,188,188,255) | (187,187,187,255) |
| sRGB 128 × linear 0.5 | (8,8) | (92,92,92,255) | (92,92,92,255) |
| Vertex colour × independent tint | (8,8) | (137,137,188,255) | (137,137,187,255) |
| Linear midpoint red/green | (8,8) | (188,188,0,255) | (187,187,0,255) |
| Linear sRGB mip of half black/white | (8,8), explicit LOD 1 | (188,188,188,255) | (187,187,187,255) |
| Imported white and black orientation markers | (8,8), fixed UVs | (255,255,255,255), (20,20,20,255) | Exact matches |
| Implicit-derivative minification | (8,8), UV scale 128 | (188,188,188,255) | (187,187,187,255) |
| Mip transition | (8,8), explicit LOD 0.25 | (240,99,99,255) | (241,99,99,255) |

Nearest repeat, mirrored repeat and clamp were sampled outside U and V independently. Six minification settings were exercised at explicit LOD 1 and 0.25. White 7 × 3 → 3 × 1 → 1 × 1 and 1 × 7 → 1 × 3 → 1 × 1 chains were sampled at levels 0–2. The 1 × 1 fallback was exercised. Intel and llvmpipe passed the implemented checks with zero validation warnings/errors through teardown. Full expected/actual logs are [Intel](evidence/m4r/readback-intel.txt) and [llvmpipe](evidence/m4r/readback-llvmpipe.txt).

One implicit-derivative minification case passed. Missing checks include broader implicit minification, asymmetric odd-size mip values, exhaustive magnification/minification combinations, and direct mip-image readback. Uniform white odd-size levels demonstrate sampled levels but cannot establish the numerical result of odd-size filtering.

## Resources, PNG and regression

The diagnostic texture counters record actual upload submission completion and texture descriptor allocation/update calls. During the XWayland resize sequence, startup and final lifetime totals were two image uploads, two texture descriptor allocations and two texture descriptor updates, with no changes through repeated swapchain rebuilds. [Log](evidence/m4r/resize-counts.txt) Camera descriptor operations are separate.

The CPU suite verifies every pixel of the 64 × 64 generated UV chart, PNG dimensions, truncated data, material/image reuse, sampler variants, invalid IDs and the aggregate image-plus-mip budget. libpng's simplified PNG_FORMAT_RGBA output is used for 8-bit RGBA, then uploaded as sRGB. Fixtures contain no embedded colour profile. Non-sRGB profile and gamma-chunk handling has not been independently tested or restricted, so broader colour-profile behavior remains open.

The current Debug CTest passed 13/13. Fresh GCC Release and Clang Debug builds each passed 13/13 at the time of their run. The CPU ASan/UBSan suite passed 9/9. Both production GLSL stages passed spirv-val for Vulkan 1.1. Intel native Wayland presented 120 frames each for the default scene, geometry arch, UV chart and stone chart with synchronization validation. llvmpipe presented 60 stone frames. A headless native Wayland compositor and XWayland exercised resize, minimize, restore and close. Missing fragment SPIR-V exited 1 with a path diagnostic and no validation message. These are bounded checks, not performance measurements.

Reproduce the core checks from the source root with the following commands.

    cmake --build build/debug
    SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
    SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/gpu_readback
    VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/gpu_readback
    cmake -S . -B build/m4r-release -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build/m4r-release
    ctest --test-dir build/m4r-release --output-on-failure
    cmake -S . -B build/m4r-clang -G 'Ninja Multi-Config' -DCMAKE_CXX_COMPILER=clang++
    cmake --build build/m4r-clang --config Debug
    VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/m4r-clang -C Debug --output-on-failure
    cmake --build build/sanitize
    ctest --test-dir build/sanitize -R 'glb_|material|scene_math' --output-on-failure
    spirv-val --target-env vulkan1.1 build/debug/shaders/scene.vert.spv
    spirv-val --target-env vulkan1.1 build/debug/shaders/scene.frag.spv

For XWayland capture reproduction, run mkdir -p build/qa followed by cc tests/m4r_window.c -o build/qa/window -lX11, then run python3 tests/m4r_capture_uv.py or python3 tests/m4r_capture_stipple.py. These optional scripts use the existing Python Pillow installation and ImageMagick import. The projection analysis additionally uses NumPy. They require an active XWayland window manager.

The requested coverage is not complete. Remaining items include the original arch GPU ID/depth isolation, additional CPU malformed/overflow cases, complete PNG colour-profile policy, failure injection, broader implicit-minification and per-level mip checks, and automated confirmation of all resource counters. Physical input and Windows, Android, split queues and other drivers remain unverified.
