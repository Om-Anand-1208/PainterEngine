# M8A — environmental rendering experiment

**Status: experimental; acceptance remains incomplete.** M7B v6 vegetation remains an experimental baseline without human artistic approval. No M8B work is included. This report distinguishes GPU measurements from the supplied CPU previews and lists the checks still needed before treating M8A as accepted.

## Implementation and preservation

The original `assets/demo/m7b-foliage-v6/v6-courtyard.glb` is unchanged. The deterministic [terrain authoring tool](../tools/assets/generate_m8a_terrain.py) composes the final committed courtyard with an original 32×32 m terrain (4,225 vertices; 8,192 triangles), a flat plaza at −0.145 m and two complete relocated v6 tree assemblies. It uses only existing project Python dependencies and refuses to overwrite different generated output. The [production importer check](../tests/m8a_assets.cpp) compares each original item, transform, vertex attribute, index, material, sampler and decoded image. The [terrain check](../tests/m8a_terrain.py) regenerates twice, compares bytes, checks winding, unit normals and contact heights. The source courtyard SHA-256 is `58ebc182cb9dd5b6c509309b01a570091dea0b1de794a61811352fba8af8c49a`; the composed GLB is `44c982f6087861f8987f781e6164fbae68677bb28a885c9ee7a52b93a57abfd8`. [Source and asset hashes](evidence/m8a/source-sha256.txt).

The supplied tests were executed before integration. The supplied-v6-derived control imported as 26 meshes/57 instances; the generated committed-v6 control imported as 28/58, and the revised scene as 28/68. The supplied CPU preview is not an engine screenshot. The generated final scene uses nine images, nine texture combinations and nine materials, with ordinary mips by default. Existing assets and coverage-mip behavior remain available.

`--environment off|daylight` is opt-in and defaults to off; daylight requires lit or shadow mode. `--fog-density` accepts finite [0,1] values only in daylight mode. Density 0 renders sky without fog; the revised default is 0.025/m after inspecting the first 0.035/m render. The analytic sky is a fullscreen triangle in the existing main pass, with depth testing and writes disabled. A 128-byte tail extends the existing 176-byte frame uniform; it carries inverse view-projection, camera position and linear sky/fog terms without changing the object push constants. The six lit fragment variants apply fog after lighting/shadow, and disabled/diagnostic branches remain off. Sky/pipeline resources are owned by the swapchain pipeline and cleaned up before its render pass; per-frame uniform writes occur after the slot fence. This is distance fog and an analytic gradient, not physical scattering, volumetrics, clouds or an HDR pipeline.

`--shadow-fit full|local` defaults to full for all assets. The explicit local experiment is restricted to the named M8A scene and excludes the unique terrain mesh from fitting bounds while still submitting all 68 scene items to the shadow pass. Its 67 fitting items are cached static copies: dynamic edits require rebuilding that selection. Terrain/casters outside the fitted frustum can be clipped and out-of-frustum receivers are lit. This experiment is neither a cascade nor a general large-world solution.

## Native visual evidence

All images below are actual Intel Iris Xe XWayland captures at 1280×720, with matched scene, camera, standard material mode, ordinary mips and 1024 shadows. They are not human visual approval.

- Eye view: [environment off](evidence/m8a/eye-off.png), [sky only](evidence/m8a/eye-sky.png), [sky and fog](evidence/m8a/eye-fog.png).
- Overview: [off](evidence/m8a/overview-off.png), [sky only](evidence/m8a/overview-sky.png), [sky and fog](evidence/m8a/overview-fog.png).
- Iteration: [first 0.035 fog eye](evidence/m8a/first-eye-fog.png), [0.025 fog before added grove](evidence/m8a/pre-compose-eye-fog.png), and the final image above. The added trees use the existing v6 geometry, not a new tree claim. The finite terrain edge, broad ground repetition, duplicated trees, flat stone and dark hard shadows remain conspicuous. The overview is diagnostic; eye-level is the primary view.
- Shadow-fit controls: eye [full 512](evidence/m8a/eye-full-512.png) / [local 512](evidence/m8a/eye-local-512.png) / [full 1024](evidence/m8a/eye-fog.png) / [local 1024](evidence/m8a/eye-local-1024.png); [overview 512 full](evidence/m8a/overview-full-512.png) / [local](evidence/m8a/overview-local-512.png) and [1024 full](evidence/m8a/overview-fog.png) / [local](evidence/m8a/overview-local-1024.png). At 512 the full/local images differ at 39,105 eye pixels and 6,554 overview pixels; at 1024 they differ at 27,071 and 4,420 of 921,600 pixels respectively. Differences are not by themselves proof of improved correctness.

## Verification

The Vulkan 1.1 shaders compiled and `spirv-val` accepted the no-tests build. In the production scene shader, Intel and llvmpipe readbacks gave RGB `126,152,170` versus expected `126,152,170` at the near fog sample and `151,172,185` versus expected `151,172,186` at the farther sample, tolerance three. Full-coverage geometry was byte-identical at zero density; masked holes revealed the sky; translation of the camera/inverse projection retained sky pixels within one byte while rotation changed them. Zero-density painterly and hybrid geometry matched their off controls; two shadow depth samples were identical with fog on and off. [Intel readback](evidence/m8a/gpu-intel.log), [llvmpipe readback](evidence/m8a/gpu-llvmpipe.log).

The controlled double-sided receiver/blocker/terrain test checks both 512 and 1024 maps and both fits on Intel and llvmpipe. Full fit sampled blocker/receiver depths `0.491729/0.501182`; local fit `0.479523/0.512286`, matching the independently projected depths within 0.00003. The receiver's shadowed and illuminated pixels matched the expected ambient/direct values within three byte channels. [Software log](evidence/m8a/shadow-fit-llvmpipe.log); the same test runs in the compiler suites. The local-fit control also confirmed an explicitly out-of-frustum terrain receiver remains lit on both drivers at both sizes. This is a controlled test, not a proof of every actual hillside caster or receiver.

A clean Debug build of the committed v6 baseline and the current build produced byte-identical 1280×720 captures with environment disabled for the original legacy stone arch and, for the v6 courtyard, standard, hybrid and painterly modes under both lit and shadow lighting. These seven cases do not cover every historical asset: [comparison log](evidence/m8a/historical-comparison.log), [script](../tests/m8a_historical_compare.py).

GCC Debug, GCC Release and Clang Debug each passed 56/56 tests: [Debug](evidence/m8a/ctest-debug.log), [Release](evidence/m8a/ctest-release.log), [Clang](evidence/m8a/ctest-clang.log). The CPU AddressSanitizer/UndefinedBehaviorSanitizer selection passed 28/28: [log](evidence/m8a/ctest-sanitize.log). The original baseline passed 50/50 before changes. Pipeline tests inject failure after sky pipeline creation and exercise a missing sky shader, then verify recovery and validation cleanliness; these are bounded failure examples, not exhaustive Vulkan fault injection. An initial Clang multi-config CTest invocation omitted `-C Debug` and ran zero tests; the reported passing run uses `-C Debug`.

The llvmpipe Vulkan subset passed 28/28: [log](evidence/m8a/ctest-llvmpipe.log). Matched llvmpipe eye controls are [off](evidence/m8a/llvmpipe/eye-off.png), [sky](evidence/m8a/llvmpipe/eye-sky.png), [fog](evidence/m8a/llvmpipe/eye-fog.png); matched [overview fog](evidence/m8a/llvmpipe/overview-fog.png) and the remaining controls are alongside them.

A deterministic 16-position offscreen camera path moves from the plaza through the arch with production scene shaders, ordinary mips, fog, sky and full-fit 512 shadows. Both drivers completed without validation messages; [Intel contact sheet](evidence/m8a/motion-intel.png), [llvmpipe contact sheet](evidence/m8a/motion-llvmpipe.png), [Intel log](evidence/m8a/motion-intel.log), [llvmpipe log](evidence/m8a/motion-llvmpipe.log). This records discrete GPU views; it does not establish temporal stability or substitute for continuous human inspection.

The final scene completed native Wayland and host XWayland resize, minimize, restore and close with daylight/local fit: [native compositor log](evidence/m8a/native-lifecycle.log), [host lifecycle log](evidence/m8a/lifecycle.log). The host forward/reverse captures were equal in that run. The headless GNOME session emitted unrelated clipboard-extension critical messages and portal warnings; its resize/minimize/restore/close script nevertheless completed. The prior separately documented nested-XWayland window-creation failure was not reproduced or resolved here. The old physical-input report applies to its earlier build; physical input on this build remains unverified.

## GPU timings and resources

Intel Iris Xe, Release, native Wayland, 1600×900, identical 68-instance scene, eye camera, standard materials, full-fit 1024 shadows, ordinary mips, FIFO. Each interleaved run used 30 warmup frames and 120 timestamp samples. Timestamps span the shadow and main passes; no GPU-to-CPU FPS claim is implied. The logs also contain CPU wall time and initialization.

| Run | Environment off median / p95 ms | Daylight median / p95 ms |
|---|---:|---:|
| 1 | 3.17589 / 3.22120 | 3.79031 / 3.85698 |
| 2 | 3.18026 / 3.23187 | 3.78120 / 3.82714 |
| 3 | 3.19016 / 3.24812 | 3.78703 / 3.84443 |

[Benchmark script](../tests/m8a_benchmark.py) and `evidence/m8a/benchmark-*.log` record each run. The median of the three run medians is 3.18026 ms off and 3.78703 ms daylight (about 0.607 ms, 19.1% in this particular test). The scene has 68 draw items per scene pass, plus one sky draw when enabled; it reports 28 unique meshes, 24,128 vertices, 72,498 indices and 1,351,624 packed geometry bytes. Intel reports 6,714,896 bytes of texture-image allocations and 9,469,952 bytes for two 1024 shadow maps; the extended uniform adds 128 bytes per frame slot. Swapchain/depth and driver bookkeeping are not included. This is a small bounded scene, not a streaming or open-world capacity estimate.

## Commands and outstanding work

```sh
python3 tasks/m8a_code/test_terrain.py assets/demo/m7b-foliage-v6/v6-courtyard.glb
python3 tasks/m8a_code/test_patch.py
python3 tools/assets/generate_m8a_terrain.py --courtyard assets/demo/m7b-foliage-v6/v6-courtyard.glb --output /tmp/painter-m8a
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json ctest --test-dir build/debug -L vulkan --output-on-failure
python3 tests/m8a_capture.py
python3 tests/m8a_benchmark.py
```

Acceptance is incomplete: visual and physical input review by the user is pending; the terrain has a visible boundary and repetition, and v6 tree junctions, foliage and stone remain artistically unresolved. Disabled-output identity has been checked for seven named historical cases, not every old asset or view. The controlled local-fit test cannot establish correct shadow coverage for all real hillside caster/receiver positions; the static fit also clips outside objects by design. The two tested sky-resource failures do not cover every possible partial Vulkan allocation. The discrete camera path is not a continuous motion-quality test. Windows, Android, other GPU vendors, split queues and device loss remain untested. Water, volumetric effects, terrain LOD/streaming and cascades remain outside M8A.
