# M8Q recovery: transactional graphics quality

**Status: transactional switching implemented; final acceptance remains incomplete.** Baseline `7d72c23` on `m7b-cutout-foliage`. M8C has not started. The prior 900.52-second mixed-settings Ultra/60 test remains historical evidence in [M8Q_REPORT.md](M8Q_REPORT.md); it was not performed on this recovery build.

## Architecture and failure handling

Ordinary scale and shadow changes keep the native swapchain, presentation semaphores, image views, fences and timing state. A replacement scene bundle and, if needed, shadow pass are built against those borrowed views. The render thread drains outstanding GPU and presentation work before the bundle pointer is swapped; on a candidate-creation failure, the active bundle, shadow pass and committed settings remain. The old bundle is destroyed before its shadow layout; framebuffer and descriptor dependencies are destroyed before their backing views. CPU settings and preferences are committed only after resource replacement succeeds. The menu reports a rejected change or an unsuccessful preference save.

This design does not use an `oldSwapchain` as a rollback mechanism. Vulkan retires a supplied old swapchain even if creation of the replacement fails; a native window also cannot have two non-retired swapchains simultaneously. See the [Vulkan swapchain reference](https://docs.vulkan.org/refpages/latest/refpages/source/VkSwapchainCreateInfoKHR.html) and [WSI specification](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html). The initial live test revealed that draining present fences left them signaled for reuse; the corrected drain now resets them after completion, with synchronization validation on subsequent tests. The [Khronos semaphore guidance](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html) describes why presentation synchronization requires special handling. Actual resize or surface loss still creates a new WSI generation; allocation failures while recreating WSI receive bounded retries with last committed options, and device loss is not treated as successful rollback.

## Evidence and gates

The native WSI remains unchanged in the exercised manual quality changes; AUTO remains unavailable. The checks below distinguish actual device work from simulation and list open acceptance items explicitly.

| Check | Result | Evidence and scope |
| --- | --- | --- |
| Production quality transactions | PASS for instrumented scope | Intel Iris Xe and llvmpipe each exercised 183 reachable failure points: 64 Medium→Ultra, 72 Ultra→Low, 47 Low→Medium. Across resumed runs, every point rejected the candidate, retained the committed scale/shadow and WSI generation, rendered 120 subsequent frames, and retried successfully. The independent all-point two-frame run also compared actual pre/post-rejection swapchain readbacks byte-for-byte. [Coverage index](evidence/m8qr/failure-coverage.json). Runs use test-enabled builds; some 120-frame chunks preceded final telemetry/error-routing changes, and llvmpipe used a smaller window. These checks do not prove every possible driver allocation failure. |
| GPU scene readbacks | PASS for exercised controls | The production pool scene, fixed camera/phase, lighting, shadow pass, native HUD and a synthetic double-sided masked panel were rendered on [Intel](evidence/m8qr/scene-intel.log) and [llvmpipe](evidence/m8qr/scene-llvmpipe.log). Intel controls changed 273,274 cloud, 105,195 water, 15,112 cutout and 24,647 shadow pixels; llvmpipe changed 271,958, 105,224, 15,116 and 24,653 respectively. Fixed scene readbacks were identical after three injected failures and a successful retry. A separate production readback verifies near-depth winner, draw order and a native HUD pixel. This does not cover both phone orientations or every feature at every failpoint. |
| Resize allocation retry | PASS for injected renderer recreation | On [Intel](evidence/m8qr/resize-injected-intel.log) and [llvmpipe](evidence/m8qr/resize-injected-llvmpipe.log), an injected failure during a requested recreation preserved committed 80%/512 settings, followed by 120 frames after a new WSI generation was created. This is a renderer-requested recreation, not a forced real device-loss event; the main loop has bounded real OOM retries but that precise driver error was not forced. |
| Android quality, preferences and lifecycle | PASS for observed scope | On the final APK, synthetic 2× pinch and Medium→Ultra→Low→Medium retained WSI generation 1 and the saved selection; five Home/return cycles, one 30-second background, same-process pose/zoom and animated phase continuity passed. No wall summaries appeared during that background interval. [Lifecycle](evidence/m8qr/android-lifecycle-0bfe/result.json). A corrupted app-private preference was ignored, a deliberately blocked save retained the previous file and displayed [SAVE FAILED](evidence/m8qr/android-preferences-0bfe/save-failure.png), and the original preference was restored. [Preference results](evidence/m8qr/android-preferences-0bfe/result.json). |
| Physical controls | USER CONFIRMED | The user reported that physical pinch in both landscape orientations, movement, RUN, JUMP, changing a preset while zoomed, and lock/unlock worked, including preservation of position and zoom, on preceding APK SHA-256 `a0bfe0dd069b8ecca55141bc3bfc3c0e9b50b1892233ce6b3ae982e042f36ccf`. After the final APK added a host-memory retry catch, the user also confirmed that pinch, movement, RUN, JUMP, preset changes while zoomed, and lock/unlock worked on the final build. The final-build recheck did not separately record each orientation. This is user-reported physical control and lifecycle verification, not artistic visual approval. |
| Historical direct rendering | PASS for this capture | A matched final-APK pool screenshot and the previous M8Q direct capture were identical at all 960,000 cropped pixels. [Comparison](evidence/m8qr/android-direct-0bfe/comparison.json). |
| Desktop window lifecycle | PASS for tested environments | The immediately preceding build completed host XWayland resize/minimize/restore/close for forward and reverse draw order without validation messages; both 960×600 captures were identical. [Summary](evidence/m8qr/x11-lifecycle-summary.log). A separate headless GNOME Wayland session on that build completed the same sequence without Vulkan validation messages; its document portal emitted a FUSE warning. [Filtered summary](evidence/m8qr/wayland-lifecycle-summary.log). |
| Live Android candidate allocation failures | NOT RUN | Linux injects actual Vulkan-owner creation failures in the production renderer. The phone APK was built without test failpoints; an actual injected Android candidate failure with physical pose, zoom and saved-file comparison has not been performed. The separate Android blocked-save test does not prove candidate-allocation rollback on that device. |
| Driver/device loss and all orientations | INCOMPLETE | The existing Android surface-loss recovery was observed; forced `VK_ERROR_DEVICE_LOST`, actual hardware OOM and all numerical readback checks at both rotated orientations were not performed. |

The supplied standalone transaction and validator tests passed, and the supplied patch was generated, inspected and corrected before integration. The first live Intel transaction attempt exposed a present-fence validation error; it is retained as [failed evidence](evidence/m8qr/transaction-intel-quick.log), and the corrected tests passed. One long Intel process was externally killed with exit 137 after stage 58; its completed stage lines were preserved and the remaining stages were run separately. The cause was not established. The coverage index records per-stage evidence rather than claiming the interrupted process completed normally.

## Final APK and phone measurements

The installed debug APK and `~/Downloads/PainterEngine-Mobile-Explore-debug.apk` have SHA-256 `0bfecee94d4e7ccce453a94d562c02f8b50476dc09841dd451979f324f953308`. The [eight interleaved final-APK cases](evidence/m8qr/android-benchmark-0bfe/runs.json) used one repeat, 300-frame windows, fixed camera and phase, standard shaders, pool or valley, and sampled PSS. The scale-only controls use 512 shadows with matched supported effects; Medium and High use 30 FPS targets. Times are milliseconds; wall is the application render-return interval, not display FPS. No complete presentation-timing windows were returned in these short runs.

| Scene | Mode | Scale / cap | GPU median / p95 | Render-return median / p95 | Sampled PSS KiB |
| --- | --- | ---: | ---: | ---: | ---: |
| pool | medium | 80% / 30 | 14.351 / 14.902 | 33.222 / 35.196 | 95,994 |
| pool | high | 100% / 30 | 20.845 / 21.557 | 33.236 / 35.589 | 115,469 |
| pool | scale-only | 65% / 60 | 10.072 / 10.695 | 16.674 / 17.962 | 92,357 |
| pool | scale-only | 100% / 60 | 15.132 / 15.800 | 16.572 / 17.732 | 107,679 |
| valley | medium | 80% / 30 | 27.951 / 28.920 | 33.469 / 35.436 | 112,612 |
| valley | high | 100% / 30 | 28.564 / 28.973 | 33.358 / 35.236 | 126,209 |
| valley | scale-only | 65% / 60 | 15.402 / 16.246 | 16.710 / 18.139 | 105,045 |
| valley | scale-only | 100% / 60 | 15.555 / 16.308 | 16.591 / 18.142 | 124,639 |

Battery temperature was 29°C and thermal status 0 during these runs. GPU timestamps are pass spans affected by scheduling, not isolated shader costs; the 30 FPS and 60 FPS spans are not directly comparable as pure GPU workload. The earlier recovery APK completed three interleaved repeats of the same eight cases, stored [here](evidence/m8qr/android-benchmark/runs.json); that APK had SHA-256 `4dc5403b6f34f3f6f32c365911eda0a776ae0cf7ffdce1147e4c7ad7917cd2f4`, so those repeats are not presented as final-hash runs. Valley showed little difference between 65% and 100% in the short 60-target test; this is not an open-world budget.

On the final APK, Medium→Ultra, Ultra→Low and Low→Medium took 252.693, 291.549 and 202.633 ms respectively in the native reconfiguration code, and the recorded simultaneous old/candidate scene-plus-shadow **image allocation requirements** were 75,543,680, 71,798,912 and 25,117,952 bytes. These are not total GPU memory: persistent swapchain colors, textures, pipelines, allocator and driver overhead are excluded. PSS sampled before/after, and touch-to-observed-commit measurements including ADB/polling overhead, are in [the device record](evidence/m8qr/android-reconfigure-0bfe/result.json). Rendering pauses during this bounded operation.

## Regression and remaining work

The full final [GCC Debug](evidence/m8qr/regression/ctest-debug-final.log), [GCC Release](evidence/m8qr/regression/ctest-release-final.log) and [Clang Debug](evidence/m8qr/regression/ctest-clang-final.log) suites each passed 66/66. The [llvmpipe Vulkan selection](evidence/m8qr/regression/ctest-llvmpipe-final.log) passed 33/33 and [ASan/UBSan CPU](evidence/m8qr/regression/ctest-sanitize-final2.log) passed 33/33. `BUILD_TESTING=OFF` built and SPIR-V validated for Vulkan 1.1. The [source checksums](evidence/m8qr/source-sha256.txt) identify the tested implementation. The required 900-second Medium/30 tests on the final APK were not run; commands are provided below. No final-build sustained thermal claim is made.

The previous 900.52-second run (approximately 14½ minutes at Ultra/60) was performed on the older M8Q APK, not this one. A current-build 900-second test and a representative large environment remain needed before proposing sustained world-scale budgets. AUTO stays disabled while validation and reliable adaptive headroom criteria remain incomplete.

## Reproduce and run independent sustained tests

From the project directory, run `cmake --build build/debug -j 4` followed by `VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure`. The coverage index links each recorded injection and retry. `python3 tools/mobile/benchmark_m8q.py --recovery --repeats 1 --adb "$HOME/Android/Sdk/platform-tools/adb" --output /tmp/painter-m8qr-benchmark` runs the targeted comparisons with thermal guards and an installed/local APK hash match.

The following commands work from any directory. Keep the phone unlocked and the app in the foreground; avoid changing quality during a matched run. The harness verifies the APK hash, logs settings changes, and stops on foreground loss, thermal status ≥3 or battery temperature ≥40°C. Stop manually if the device becomes uncomfortable. They run independently and have not yet been completed for this APK.

Pool Medium/30:

```bash
python3 "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter/tools/mobile/soak_android.py" --adb "$HOME/Android/Sdk/platform-tools/adb" --output "$HOME/Downloads/PainterEngine-M8QR-pool-$(date +%Y%m%d-%H%M%S)" --seconds 900 --scene pool --style anime --effects all --quality medium --fps-cap 30 --explore on --apk "$HOME/Downloads/PainterEngine-Mobile-Explore-debug.apk"
```

Valley Medium/30:

```bash
python3 "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter/tools/mobile/soak_android.py" --adb "$HOME/Android/Sdk/platform-tools/adb" --output "$HOME/Downloads/PainterEngine-M8QR-valley-$(date +%Y%m%d-%H%M%S)" --seconds 900 --scene valley --style anime --effects clouds --quality medium --fps-cap 30 --explore on --apk "$HOME/Downloads/PainterEngine-Mobile-Explore-debug.apk"
```

For an additional higher-stress pool run, use the following independent Ultra/60 command. A successful high-setting run does not replace the matched Medium/30 tests or establish that all lower settings will behave identically.

```bash
python3 "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter/tools/mobile/soak_android.py" --adb "$HOME/Android/Sdk/platform-tools/adb" --output "$HOME/Downloads/PainterEngine-M8QR-pool-ultra-$(date +%Y%m%d-%H%M%S)" --seconds 900 --scene pool --style anime --effects all --quality ultra --fps-cap 60 --explore on --apk "$HOME/Downloads/PainterEngine-Mobile-Explore-debug.apk"
```
