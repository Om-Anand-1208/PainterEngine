# M8 mobile exploration and recovery

**Status: experimental and incomplete.** Based on `99f5db2` on `m7b-cutout-foliage`. The same C++/SDL3/Vulkan application now has an opt-in exploration path, and the installed APK defaults to it for interactive valley launches. The user confirmed that movement/look, RUN, RESET and the TPS/FPS controls worked on the Galaxy M05; this is a control check, not artistic approval or comprehensive lifecycle acceptance. No M8B work was started.

## Build and assets

The arm64 APK installed on the Galaxy M05 and copied to Downloads is 6,338,721 bytes with SHA-256 `7bd80da3665251bc09fa7a21fb08b90ab82c684e211af5fb55eb629a549cc687`. It is debug-signed, not a store release. NDK 28.2.13676358, Android SDK build-tools 35.0.0, the previously approved SDL 3.4.22 and libpng 1.6.59 source builds, and existing offline packaging scripts were used. No system package was installed. The APK signature, 16 KiB alignment, existing APK audit, fourteen Vulkan 1.1 SPIR-V modules, and presence of the new mannequin and HUD shaders were checked; no network or external-storage permission was added. [Source checksums](evidence/m8-mobile-continue/source-sha256.txt). See the earlier [mobile report](M8_MOBILE_REPORT.md) for the sanitized device capabilities, source provenance and prior 72 runs.

The original procedurally generated neutral adult mannequin is a static 1.78 m, 1,998-vertex, 3,904-triangle single-draw GLB with a 2×2 texture. It has no rig or walking animation; it slides during movement. SHA-256 `f17a0a0369cd6a6179095fb178a83ccc4266bfcd03ce5affbbf91135cbe819e8`. The supplied host tests and CPU preview were executed and inspected before integration; they do not establish GPU appearance. The generator lives in `tools/mobile/generate_mannequin.py`.

## Recovery and interaction

On Android, typed Vulkan results separate `VK_ERROR_SURFACE_LOST_KHR` from device loss and other failures. The renderer and device are destroyed in dependency order and recreated with bounded retries when a foreground drawable is available, while the CPU scene, player and camera stay outside the GPU session. Touch state and interval samples are cleared on loss. The existing present-fence drain is retained; device loss is not automatically recovered.

On the M05, five automated Home/return cycles on the exploration build encountered real surface loss and rebuilt the GPU session in the **same process**, preserving the recorded feet, eye, yaw and view in all five. The log includes actual acquire and present losses. The observed 8.28–8.62 second cycle times include deliberately waiting in Home and ADB operations, so they are not isolated resume latency. No new 300-frame wall summary appeared in each 1.2-second background observation, which alone cannot prove absence of background rendering. [Results](evidence/m8-mobile-continue/explore-check/verify.json), [sanitized session and pose log](evidence/m8-mobile-continue/explore-check/recovery-events.log). The earlier intermediate recovery build also passed a separate injected touch/Home smoke check. No claim is made for Android validation layers, process-death restoration, repeated lock/unlock, injected device loss or retry exhaustion on the device.

The left joystick moves, right dragging looks, RUN is held, RESET returns to the validated spawn, and the button labelled TPS/FPS changes perspective without moving the feet. The mannequin and its shadow are omitted in first person. Ground queries use selected transformed terrain, path and floor triangles; conservative authored boxes block selected walls, pillars and tree trunks, while leaving the arch opening. The camera boom is shortened by those boxes. This is a bounded prototype, not general physics, gravity, collision against every object, or a navigation mesh. Only the valley courtyard currently supports exploration. [Third-person screenshot](evidence/m8-mobile-continue/explore-check/third-person.png) and [first-person screenshot](evidence/m8-mobile-continue/explore-check/first-person.png) are cropped actual phone captures from the same feet position. The shots are not display-calibrated. Automated joystick movement changed the feet from `(0, 0, 4.5)` to approximately `(0.0017, 0.075, 3.782)` and RESET restored the spawn. Multi-finger ownership and obstruction/ground queries also have host tests; both landscape rotations, wall/arch traversal, edge cases and precise collision coverage still need further device checks.

## Short device measurements

Three interleaved 300-sample runs per mode, standard valley, 512 shadows, daylight, 1600×720, ordinary mips. Numbers are medians of per-run medians; p95 is the range of the three independent p95 values. Wall samples are render-return intervals, not display FPS; GPU timestamp spans can include scheduling or synchronization. PSS is a point-in-time sample, not peak or GPU memory.

| Mode | Wall median / p95 range (ms) | GPU median / p95 range (ms) | Sampled PSS range (KiB) |
| --- | ---: | ---: | ---: |
| Historical control, no actor/HUD | 16.662 / 17.643–17.734 | 15.030 / 15.326–15.392 | 132,092–134,527 |
| Third person, actor and HUD | 16.667 / 17.404–17.831 | 14.960 / 15.231–15.298 | 132,175–136,399 |
| First person, HUD | 16.677 / 17.429–17.770 | 14.973 / 15.228–15.366 | 130,064–135,818 |

These modes have different camera positions and visible geometry; they do **not** isolate HUD or actor cost. Battery readings were 32°C with thermal status 0. [All nine runs](evidence/m8-mobile-continue/benchmark/runs.json). An initial benchmark harness failed to parse the leading whitespace in epoch-formatted logs; it was corrected before the nine recorded runs. The five-cycle and benchmark evidence was collected with APK SHA-256 `ddb254cdc5df9e1152fd09131cb7c9c5bc0bf0c4cf3ef66ebe2aa51d528d5ddc`. The final APK differs by a reset fix that allows a return to spawn across an obstacle; a 10-second exploration smoke run was then performed on the final APK. The earlier measurements are not presented as measurements of the final binary.

## Regression and verification

GCC Debug and Release and Clang Debug each passed **58/58** tests; the ASan/UBSan CPU selection passed **30/30**, and the llvmpipe Vulkan subset passed **28/28**. `BUILD_TESTING=OFF` compiled. [Debug](evidence/m8-mobile-continue/ctest-debug.log), [Release](evidence/m8-mobile-continue/ctest-release.log), [Clang](evidence/m8-mobile-continue/ctest-clang.log), [sanitizer](evidence/m8-mobile-continue/ctest-sanitizer.log), [llvmpipe](evidence/m8-mobile-continue/ctest-llvmpipe.log). Initial Clang/sanitizer compilation exposed a missing C++20 feature declaration on the new standalone test target, which was fixed; the first Clang CTest invocation also needed `-C Debug` for its multi-config generator. The final commands above passed. The new `mobile_explore` host test uses explicit checks. Historical benchmark presets and old assets remain available, including `--es painter_explore off` for the interactive Android legacy control.

The final APK's 10-second harness smoke recorded 32°C, thermal status 0 and a maximum sampled PSS of 136,383 KiB; this only verifies short execution. [Smoke data](evidence/m8-mobile-continue/soak-smoke/soak.json). The standalone soak harness was subsequently strengthened to check process continuity and collect final windows; those last harness changes have not been re-run on the phone. The previously interrupted 375.74-second run belongs to the older no-exploration build. A subsequent user-run 900.1-second test is recorded below.

## User-run 15-minute test

The user subsequently reported completing the requested test. The [saved numeric result](evidence/m8-mobile-continue/soak-user-completed.json) reports 900.1 seconds of the 900-second request and `completed: true`, with 59 thermal/memory samples and 180 complete 300-sample windows each for GPU and wall intervals. Peak sampled battery temperature was 33.0°C, Android thermal status stayed 0, and maximum sampled process PSS was 125,057 KiB. The median of the first 12 GPU-window medians was 14.8205 ms and the last 12 was 14.7169 ms; maximum window p95 was 15.4828 ms. Corresponding wall values were 16.6707 ms, 16.7072 ms and 18.3052 ms; one wall window reported a 0.00333 fraction over 33.33 ms, with a maximum observed interval of 35.2388 ms. No GPU windows reported a threshold miss. These are timestamp spans and render-return intervals, not display FPS; PSS is sampled, not peak GPU memory. Sample gaps reached 16.21 seconds.

This test was run after the prior exploration APK was supplied and before jump was added. The JSON does not embed an APK checksum or scene configuration, so those cannot be independently verified from the saved data alone. It must not be treated as a sustained test of the later jump APK or as evidence about other devices.

## Standalone 15-minute test

Connect the phone with USB debugging, keep PainterEngine in the foreground, and run the following on the development laptop. This intentionally force-stops only PainterEngine before starting a fresh test. The harness samples thermal status and battery temperature, stops at status 3 or 40°C, on missing thermal/process data, foreground loss, process change or other errors, and backgrounds the app on exit. Stop it with Ctrl+C if the phone feels uncomfortable or you need it. The result directory is outside the repository; inspect it for personal information before sharing. Requires the already-used Python Pillow package and Android platform tools.

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
python3 tools/mobile/soak_android.py --adb "$HOME/Android/Sdk/platform-tools/adb" --seconds 900 --explore on --output "$HOME/Downloads/PainterEngine-soak"
python3 tasks/mobile_next_code/soak_eval.py "$HOME/Downloads/PainterEngine-soak/soak.json"
```

Use `--explore off` for the historical no-actor control. A complete test must be uninterrupted and report `completed: true` with at least 900 seconds; do not combine partial runs or infer thermal readiness from them.

## Remaining work

Repeat the uninterrupted thermal run for the later jump build, and complete thorough multi-touch and collision tests on varied devices and both landscape orientations, 30-second background and lock/unlock cycles, failure-injection and validation-layer testing, full collision and visible-character review, and reproducible matched-view isolation of HUD and mannequin costs. Android device loss, OS process death, animation, general physics, localization and accessibility remain outside this prototype. Human visual/artistic approval remains pending.
