# M5 acceptance report

**Gate: PASS for the specified Linux M5 checks.** Hard directional shadows are implemented; optional PCF is deferred. M6 has not started. This report supersedes the earlier checkpoints, preserved in [prior M5 report](evidence/m5b/prior-M5_REPORT.md). The limits below are not a claim of universal driver coverage or an open-world shadow solution.

## Environment and source

6 December 2026, Fedora Linux 45; Intel Iris Xe ADL GT2 and llvmpipe LLVM 23.1.5, Mesa 26.2.8; graphics and presentation family 0. GCC 16.2.1 and Clang 23.1.6, Ninja, Vulkan 1.1 SPIR-V. Debug runs used Khronos validation and `VK_LAYER_VALIDATE_SYNC=1`; validation counters were checked through teardown. No Git repository was present. The supplied 63-file M5A manifest verified before changes. [Before manifest](evidence/m5b/source-before.sha256), [final source manifest](evidence/m5b/source-final.sha256): manifest SHA-256 `e61093af8e09c583cbfff85e83618cfddc1734dbbde2868396490d4c21d6126e`. Manifest covers CMakeLists.txt, src/, shaders/ and tests/. No packages were installed.

## Acceptance

| Criterion | Result | Command, expected and observed | Evidence / limitations |
|---|---|---|---|
| Existing M4-R and M5A tests | PASS | Original 22 retained; final Debug, Release and Clang each passed 25/25. | [Debug](evidence/m5b/final-debug.log), [Release](evidence/m5b/final-release.log), [Clang](evidence/m5b/final-clang.log) |
| M5A light math, invalid input and normals | PASS | CPU tests, live renderer rejection/recovery and GPU normal/colour tests retained. | See [M5A continuation evidence](evidence/m5-continue/) and current suite logs. |
| Sampled depth and per-frame resources | PASS | Combined usage/format/extent query; D32_SFLOAT at 512, 1024 and 2048 on both tested devices. Two separate depth images, views, framebuffer and descriptor sets; resources survive swapchain recreation. | [Intel readback](evidence/m5b/shadow-gpu-intel.log), [llvmpipe readback](evidence/m5b/shadow-gpu-llvmpipe.log), [2048 Intel](evidence/m5b/size-2048.log). D16 fallback is implemented but not exercised. |
| Lit/occluded, blocker, light, ambient, outside | PASS for named samples | GPU tests at 512 and 1024 cover blocker present/removed/moved, colour texture, changed light, outside coverage and ambient retention. | Readback logs above. |
| Self-shadow, order, camera, depth | PASS for named controls | Receiver alone remains lit; distinct-depth reverse order matches. Camera-shift sample preserves world shadow. GPU depth readback gives blocker 0.3 and receiver 0.5, tolerance 0.00003. | Readback logs above. Fitted-projection CPU test checks transformed corners, near-axis light, empty scene, zero direction and extreme bounds. |
| Optional PCF | NOT RUN | Deferred; hard nearest-filter shadow used. | No soft-shadow claim. |
| Resource failpoints and cleanup | PASS for controlled boundaries | 19 injected ownership failures on each device followed by valid creation; no Vulkan validation messages. | [Intel](evidence/m5b/failures-intel.log), [llvmpipe](evidence/m5b/failures-llvmpipe.log). These are bounded injected failures, not real device loss. |
| GCC Debug / Release / Clang Debug | PASS | 25/25 each with current source. | Suite logs above. |
| ASan/UBSan CPU | PASS | All 15 CPU CTest cases passed under Clang ASan/UBSan. | [log](evidence/m5b/final-sanitizer.log); no GPU sanitizer claim. |
| Production build and SPIR-V | PASS | `BUILD_TESTING=OFF` built; `spirv-val --target-env vulkan1.1` passed all four current modules. | No package installation. |
| Intel / llvmpipe presentation | PASS | Intel 150 frames each legacy/lit/shadow on lighting stage and 120 textured shadow arch; llvmpipe 60 shadow frames. | [legacy](evidence/m5b/timing-legacy.log), [lit](evidence/m5b/timing-lit.log), [shadow](evidence/m5b/timing-shadow.log), [arch](evidence/m5b/arch-shadow-intel.log), [llvmpipe](evidence/m5b/shadow-llvmpipe.log). |
| Validation and window lifecycle | PASS for tested paths | Native Wayland and XWayland shadow-mode resize/minimize/restore/close completed with no Vulkan validation diagnostics. Two frame slots were reused during multi-frame presentation. | [Native](evidence/m5b/native-lifecycle-final.log), [XWayland](evidence/m5b/xwayland-lifecycle-final.log). Headless compositor emitted unrelated desktop-service warnings. |
| Captures and GPU depth evidence | PASS | Actual Intel XWayland captures: [legacy](evidence/m5b/legacy-final.png), [lit](evidence/m5b/lit-final.png), [shadow](evidence/m5b/shadow-final.png), [textured arch lit](evidence/m5b/arch-lit-final.png), [textured arch shadow](evidence/m5b/arch-shadow-final.png). Actual depth values are in GPU readback logs. | Visual inspection is limited to these scenes and viewpoints. |
| Comparable timing / memory | PASS for measured device | Same fixed stage, 1600×900, Debug, 30 warmup/120 GPU samples per mode; actual allocation requirements logged. | Results below; FIFO presentation, no FPS extrapolation. |

## Architecture, light convention and resource lifetime

`scene/ShadowProjection.hpp` transforms all local mesh AABB corners, including off-camera objects, into world bounds before acquisition. A sphere around these bounds is padded by 5% plus 0.05 units, with bounded local-scene range; light direction points from surface to light. The right-handed light view looks from `center + direction * 2*radius` at the center, switching the up axis near vertical. Orthographic depth is zero to one, from 0.05 to `4*radius`; projection Y is flipped once. Shadow UV is `clip.xy/clip.w * .5 + .5`. Camera movement does not enter the fit. This is local-scene coverage, not streaming or cascaded open-world coverage.

`ShadowMaps` owns two depth images, allocations and depth-aspect views plus a nearest sampler. `ShadowPass` owns its depth-only render pass, framebuffers, shadow descriptors and pipeline. The pass uses original mesh buffers and transforms, a 128-byte push constant, clears to 1 and stores. Each frame-slot fence is waited before its image, descriptor and frame uniform are reused. Full-frame Vulkan 1.1 dependencies order prior fragment reads before depth writes, and early/late depth writes before fragment sampling. Images finish in depth-read-only layout. Resources are not rebuilt on swapchain resize and are destroyed after GPU idle. A combined depth/sampling/transfer usage is requested only where supported, enabling diagnostic depth readback without making transfer support mandatory for rendering.

The main colour pass retains LESS depth testing. A distinct production shadow fragment shader uses a nearest depth comparison, lit outside the clip volume, with receiver bias `0.0015 + 0.004*(1-clamp(dot(N,L),0,1))` in normalized light depth. Linear colour is `base * clamp(ambient + direct * max(dot(N,L),0) * visibility,0,1)`; ambient survives shadow. Texture sampling decodes sRGB and the sRGB attachment performs the sole output encoding. Legacy and diagnostic pipelines retain their specialization paths. There is no PCF, HDR, PBR, cascade or point-light implementation.

Source map: frame scheduling and timestamp queries in `src/render/Renderer.*`; depth allocation and capability selection in `ShadowMaps.*` and `Depth.*`; depth pass and ownership in `ShadowPass.*`; projection in `src/scene/ShadowProjection.hpp`; shader sampling in `shaders/shadow_scene.frag`; depth vertex stage in `shaders/shadow.vert`; CPU/GPU/failure checks in `tests/shadow_projection.cpp`, `tests/shadow_gpu.cpp` and `tests/shadow_failures.cpp`.

## Numerical results

At 512 and 1024, Intel white shadowed `(89,123,149)` versus expected `(89,124,149)`, lit `(218,203,187)` versus `(218,203,188)`, and grey-textured shadow `(40,59,72)` versus `(40,59,72)`, all within 3 bytes. llvmpipe results are within the same tolerance. Changed light produced lit `(191,184,177)` versus `(192,185,177)` and a displaced shadow `(89,123,149)` versus `(89,124,149)` on Intel. With camera moved, the corresponding shadow sample remained ambient-only. Blocker removal/movement restored the expected lit output; distinct-depth draw reversal matched. Actual copied D32 depth for blocker and receiver was `0.3` and `0.5`, expected `0.3` and `0.5`, tolerance 0.00003. Transfers use depth aspect, layout barriers, a fence and noncoherent invalidation via `Buffer::read`.

## Performance

Same Intel Iris Xe, 1600×900, fixed lighting stage, Debug build, native Wayland FIFO, 150 frames per run. GPU timestamps bracket the command buffer; 30 warmup frames were discarded, then 120 samples. Timestamp valid bits 36 and period 52.0833 ns; query results are read after the slot fence and wrap masked. These are GPU elapsed measurements, not FPS or CPU time; run-to-run scheduling and power-state variation are visible.

| Mode | Median GPU ms | p95 GPU ms | CPU timing | Shadow image allocation |
|---|---:|---:|---|---|
| Legacy | 0.324219 | 0.344219 | Not measured | 0 |
| Lit | 0.182656 | 0.325729 | Not measured | 0 |
| Hard shadow, 1024 | 0.312240 | 0.584896 | Not measured | Intel 9,469,952 bytes actual; 8,388,608 logical texel bytes |

[Legacy timing](evidence/m5b/timing-legacy.log), [lit timing](evidence/m5b/timing-lit.log), [shadow timing](evidence/m5b/timing-shadow.log). llvmpipe actual allocation for two 1024 D32 images was 8,388,608 bytes; Intel 2048 two-image allocation was 37,879,808 bytes. These values exclude descriptors, framebuffers and other engine resources. The numbers are a single short comparison and do not establish which mode is consistently faster.

## Visual artifacts and platform limitations

The original fixed-bias capture showed striping on the blue cube and sphere. The bounded angle-dependent receiver bias removed the obvious striping in the final tested view; cast shadows remain visible. Fine shadow edges remain hard and aliased, and bias can detach shadows or permit acne for other scales/angles. No general guarantee about peter-panning or coverage outside the bounded test scenes is made. The original overlapping arch may remain order-dependent at equal-depth ties, as documented in M4-R. Windows, Android, split queues, D16 fallback, other GPU families and device-loss recovery remain unverified. The user's prior 11/11 physical controls were reported for M4-R; M5 physical controls were not retested.

## Reproduction commands / unresolved items

```sh
cmake --build build/debug -j3
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/shadow_gpu
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/shadow_failures
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json ./build/debug/shadow_gpu
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --scene lighting --lighting shadow --shadow-size 1024 --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --scene lighting --lighting shadow --benchmark --frames 150
SDL_VIDEO_DRIVER=x11 VK_LAYER_VALIDATE_SYNC=1 python3 tests/m5b_lifecycle.py
cmake --build build/final-release -j3
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/final-release --output-on-failure
cmake --build build/final-clang -j3
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/final-clang -C Debug --output-on-failure
cmake --build build/sanitize -j3
ctest --test-dir build/sanitize -R 'shadow_projection|draw_validation|lighting_cpu|glb_|png_|material|scene_math' --output-on-failure
cmake --build build/final-no-tests -j3
for s in build/debug/shaders/*.spv; do spirv-val --target-env vulkan1.1 "$s"; done
```

Native Wayland lifecycle was run using `gnome-shell-test-tool --headless` and `tests/m5b_wayland_lifecycle.js`; see its log. Optional PCF and the listed platform/device limitations remain outside the mandatory tested gate. M6 has not started.
