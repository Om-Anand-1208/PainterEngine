# M8B — first-person pinch and experimental environment

**Status: implemented and instrumented; physical and artistic acceptance remains incomplete.** Based on `a53a8cb` on `m7b-cutout-foliage`. The updated APK is installed on the Samsung Galaxy M05 and saved as `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`. It is 6,391,974 bytes; SHA-256 `72177ebbe57b8e01ab7ef77606c2ea3cf3e11afb24ca78b7bce4ed8e6878fde1`. This is a debug-signed experimental build, not a release. [Source checksums](evidence/m8b/source-sha256.txt). M8C has not started.

## A. First-person and pinch

Exploration is first-person only. The active mannequin registration, draw and shadow were removed; its original asset and history remain in the repository. The APK and app-owned staging were checked to exclude the mannequin. The left joystick, right-side one-finger look, RUN, JUMP, RESET and crosshair remain. Two free camera-area fingers change optical zoom continuously from 1× to 3×; movement and button fingers keep separate ownership. Pinch suppresses look and clears pending look on handoff. RESET restores 1×. The existing historical explore-off path and benchmark presets remain available.

The supplied controller tests passed, and the actual camera projection test verifies a 1× default identical to the previous projection, 1.5×/2×/3× matrix scale ratios and inverse-projection alignment. An explicit debug-only Android probe dispatched multi-pointer `MotionEvent`s through SDL's normal touch listener. On the M05, it reached 2× (27.410° FOV) and 3× (18.468° FOV); each retained feet, eye, yaw, zoom and FOV across a real surface loss and same-process recovery. [2× evidence](evidence/m8b/pinch-probe.json), [3× evidence](evidence/m8b/pinch-3x/pinch-probe.json). These are instrumented events, not human physical pinch tests. [1×](evidence/m8b/pinch-3x/pinch-before.png) and [3×](evidence/m8b/pinch-3x/pinch-after.png) are actual cropped phone frames. Against centered optical resampling, 96.84% of a 183,000-pixel 3× ROI was within eight code values per channel; the corresponding 2× figure was 82.12%. Resampling, texture filtering and fixed-size HUD pixels contribute error; this comparison is not exact pixel identity. [Method and results](evidence/m8b/pinch-3x/optical-3x.json). The 2× probe used the A-only APK `27bd31540dd192eff2e5ff0e3b6b274b0ad40c27b8cea2ca0d895e36c3b69db7`; the 3× probe used the final APK.

Physical pinch in both orientations, human assessment of handoff and sensitivity, and simultaneous real fingers with movement/jump remain unverified. The user was invited to test; no physical result was available at report time. Android validation layers were not available in the previously recorded device inventory.

## B. Water, clouds and courtyard

`--daylight-style classic|anime`, `--clouds on|off`, `--water on|off` and `--effect-phase 0..2pi` are opt-in. Defaults preserve the classic sky, lighting and historical art modes. Effects require daylight and lighting; water rejects painterly/hybrid, missing or duplicate named surfaces, unsuitable materials, nonfinite/singular/reflected transforms and nonhorizontal or non-upward-facing vertex normals. The explicitly named opaque water surface stays depth-tested, receives shadows and is omitted from the shadow caster pass. It uses filtered procedural ripples, approximate sky reflection/Fresnel and shadow-attenuated glint; it has no refraction, scene reflections, transparency or swimming. Clouds are two procedural noise bands in the existing full-screen sky pass, fading toward the horizon; they are not volumetric. Animation phase advances only during active frames and lives outside the recoverable GPU owner. Phase retention through a live loss has not been directly instrumented.

The original 12×12 m diagnostic [pool courtyard](../assets/demo/m8b/pool-courtyard.glb) imports through the existing GLB path: 6 meshes, 9 draw items and 670 triangles including the two-triangle water plane. The supplied asset was imported and rendered before integration. The canonical `tools/m8b/generate_pool.py` reproduced the integrated 115,328-byte GLB (SHA-256 `1b4554745d912f1bd565f6b95d2f9cac2b36a9475a1a437e3da76ced9b78f9b3`) in this environment. The composition is intentionally sparse and is not a finished environment. The deck is walkable; conservative authored obstacles block the basin and selected architectural pieces. These bounds are not a general collision or navigation system.

At identical fixed camera, lighting, resolution and phase: [effects off](evidence/m8b/pool-off.png), [clouds only](evidence/m8b/pool-clouds.png), [water only](evidence/m8b/pool-water.png), and [both](evidence/m8b/pool-all.png) are actual M05 Vulkan captures. [Phase 0.2](evidence/m8b/pool-all-phase-02.png) changes 151,616 pixels against phase 0, including 64,715 in a selected water ROI and 77,891 in a selected sky ROI; these ROIs overlap neither system UI nor each other. A [five-frame actual-device animation](evidence/m8b/motion/pool-animation.gif) has approximately 1.1–1.2 seconds between captures, with 124,742–125,408 changed pixels per adjacent pair. This sparse sample demonstrates change, not smoothness or absence of flicker. No human artistic approval is claimed; dedicated near, grazing and far continuous-motion reviews remain open.

The appended std140 effect vector is 16 bytes at offset 304; `FrameUniform` is 320 bytes. SPIR-V disassembly confirmed offset 304 in all three modified fragment shaders, and all packaged shaders passed Vulkan 1.1 validation. Existing descriptor and buffer ranges use `sizeof(FrameUniform)`. The extra requested frame-uniform data is 32 bytes across two frame slots, excluding allocator alignment; no new texture or render pass is required. The pool's four generated RGBA texture base levels total approximately 851,968 logical bytes, or about 1,135,952 bytes including complete mip chains; actual Vulkan allocation and driver overhead were not measured. The exact APK and point-in-time PSS figures below are not GPU allocation measurements.

## C. Numerical verification and regression

The production offscreen GPU test passed on [Intel Iris Xe](evidence/m8b/gpu-intel.log) and [llvmpipe](evidence/m8b/gpu-llvmpipe.log): clouds changed 54 of 256 sky pixels and left a fully covered opaque foreground unchanged; tagged water changed output, animated, repeated deterministically at fixed phase, matched phase wrap within zero 8-bit code values, stayed behind foreground depth, cast no sampled shadow depth, and received a blocker's shadow (sampled RGB sum 564 → 502). Explicit-LOD diagnostics remain unaffected. This is a bounded test, not a complete numerical proof for every camera or material. CPU checks also exercised malformed water material/transform/normal/plane data, effects bounds and std140 layout. CLI checks rejected painterly water, clouds without daylight, a missing named water surface and nonfinite phase. Existing validation/resource tests were retained; M8B-specific GPU allocation-failure injection has not been added.

GCC Debug, GCC Release and Clang Debug passed **62/62** each; the ASan/UBSan CPU selection passed **33/33**; the llvmpipe Vulkan subset passed **29/29**. `BUILD_TESTING=OFF` compiled. [Debug](evidence/m8b/ctest-debug.log), [Release](evidence/m8b/ctest-release.log), [Clang](evidence/m8b/ctest-clang.log), [sanitizers](evidence/m8b/ctest-sanitize.log), [llvmpipe suite](evidence/m8b/ctest-llvmpipe.log). The existing numerical sky, cutout and shadow regressions passed with effects disabled, but a full-image comparison to the clean pre-M8B build has not been completed. The host XWayland resize/minimize/restore/close run passed without Vulkan validation messages; its forward/reverse captures differed at five pixels. [Log](evidence/m8b/x11-lifecycle.log). The native Wayland automation also completed its resize/minimize/restore/close sequence; its host emitted a separate document-portal FUSE warning. [Filtered log](evidence/m8b/wayland-lifecycle-summary.log). Nested XWayland is not claimed fixed.

On Android, five automated Home/return cycles retained process and recorded pose; the 1.2-second background-summary checks are too short to establish a 30-second no-render guarantee. [Lifecycle results](evidence/m8b/lifecycle/verify.json). Actual device loss, lock/unlock, both rotations, and live animated-phase continuity across recreation remain open.

## Phone performance

Three interleaved runs per case, 300-sample windows, native 1600×720, standard shading, 512 shadows, ordinary mips, fixed phase 0, exploration off and the same fixed camera per scene. GPU and wall values are medians of the three window medians, followed by the range of their individual p95 values in milliseconds. They are GPU timestamp spans and render-return intervals, not presentation FPS.

| Scene | Daylight | Effects | GPU median; p95 range | Wall median; p95 range |
| --- | --- | --- | ---: | ---: |
| pool | classic | off | 14.860; 15.134–15.185 | 16.670; 17.611–17.755 |
| pool | anime | off | 14.877; 15.105–15.156 | 16.660; 17.581–17.636 |
| pool | anime | clouds | 14.595; 15.242–15.279 | 16.677; 17.545–17.813 |
| pool | anime | water | 14.823; 15.023–15.100 | 16.652; 17.541–17.692 |
| pool | anime | both | 15.005; 15.227–15.249 | 16.676; 17.569–17.591 |
| valley | anime | off | 14.896; 15.317–15.378 | 16.696; 17.516–17.773 |
| valley | anime | clouds | 15.089; 15.597–15.849 | 16.658; 17.566–17.655 |

Relative to pool anime/effects-off, the median GPU spans changed by −0.282 ms for clouds, −0.054 ms for water and +0.128 ms for both; valley clouds changed by +0.193 ms. These small differences and negative deltas indicate measurement noise/scheduling effects, not negative or zero rendering cost. The spans cluster near the FIFO presentation interval, so they do not isolate shader execution reliably; use lower-level profiling before choosing a mobile budget. The reported p95 spans stay below the provisional 20–25 ms planning range in these short, small-scene cases, but they do not establish sustained 30 fps or a world-scale budget. Battery readings were 27–28°C with thermal status 0. Point-in-time PSS ranged 48,825–100,778 KiB and includes some early startup samples; it is not peak process or GPU memory. [All 21 runs](evidence/m8b/bench/runs.json) and [summaries](evidence/m8b/bench/summary.json).

A separate three-run comparison kept the valley scene, anime daylight, effects off, exploration HUD on, camera position and 512 shadows, with instrumented pinch to 3×. At 1×, GPU median-of-medians was 15.054 ms (individual p95 15.270–15.391 ms) and wall median 16.650 ms (p95 17.205–17.737 ms). At 3×, GPU median was 14.850 ms (p95 15.064–15.135 ms) and wall median 16.686 ms (p95 17.289–17.681 ms). The different framing changes visible geometry and fixed HUD text; this is not an isolated pinch-processing cost or proof that zoom improves performance. [Six runs](evidence/m8b/bench-pinch/runs.json).

## Commands and remaining work

To open the pool on the installed phone from the laptop:

```bash
ADB="$HOME/Android/Sdk/platform-tools/adb"
"$ADB" shell am force-stop org.painterengine.mobile
"$ADB" shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene pool --es painter_run interactive --es painter_explore on --es painter_daylight_style anime --es painter_effects all
```

The updated sustained-test harness was smoke-tested for 10.17 seconds on the final APK: it verified that the installed and local APK hashes matched, checked the actual boot configuration and recorded four complete 300-sample timing windows, with 27°C and thermal status 0. [Smoke record](evidence/m8b/soak-smoke/soak.json). It was not run for 900 seconds on this APK. To run the 15-minute pool test independently, with the phone connected and PainterEngine left in the foreground:

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
python3 tools/mobile/soak_android.py --adb "$HOME/Android/Sdk/platform-tools/adb" --apk "$HOME/Downloads/PainterEngine-Mobile-Explore-debug.apk" --scene pool --style anime --effects all --explore on --seconds 900 --output "$HOME/Downloads/PainterEngine-M8B-soak"
python3 tasks/mobile_next_code/soak_eval.py "$HOME/Downloads/PainterEngine-M8B-soak/soak.json"
```

The harness force-stops only PainterEngine at the start, checks APK hash, version, boot settings, foreground and process continuity, and stops for missing thermal/memory data, Android thermal status ≥3 or battery ≥40°C. Stop it with Ctrl+C if the phone feels uncomfortable or you need it. Screenshots are cropped to the game area; inspect evidence before sharing. No final-build sustained result should be claimed until an uninterrupted completed run exists.

Remaining work includes physical pinch and multi-finger interaction in both landscape orientations; lock/unlock and 30-second background checks; exact phase continuity across recovery; full pre-M8B image-identity comparison and M8B-specific GPU failure injection; near/grazing/far motion and artistic review; a full final-build sustained run; and testing on more devices. Water is opaque and approximate; pool collision is authored and incomplete; the miniature scene does not predict large-world performance. No M8C work was started.
