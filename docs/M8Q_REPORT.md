# M8Q — native quality and frame pacing

**Recovery update:** The quality-switch rollback blocker reported below was addressed in the subsequent [M8Q recovery work](M8Q_RECOVERY_REPORT.md), with remaining acceptance limits documented there. The measurements and 900-second run in this report remain historical evidence for their recorded APK hashes.

**Status: experimental; acceptance incomplete.** The installed debug APK and `~/Downloads/PainterEngine-Mobile-Explore-debug.apk` have SHA-256 `b99732fc5e796b23f920533157640d5e5b9ab4e55c8cbebdcb248dbbc06d6183`. This is not a release build. Current branch is `m7b-cutout-foliage`; baseline was `d3364ad`. No M8C work was started. A 900-second mixed-settings run was completed, mainly at Ultra/60 FPS; physical pinch/visual approval and the additional checks below remain open. The earlier M8B physical acceptance is not substituted for current-build testing.

## Implementation

Scene rendering below 100% uses one color/depth target per in-flight slot at the requested pixel dimensions, followed by a shader composite and native-resolution HUD in a single presentation pass. The historical direct path remains the default and is also used at 100%, unless the desktop diagnostic `--force-composite` is requested. The color image uses the swapchain's sRGB format; unsupported sampled formats log a direct-path fallback and effective scale. Two target pairs cost 9,621,632 bytes at 65% and 13,366,400 bytes at 80% on this device, in addition to native swapchain storage; these are requested Vulkan image allocation sizes, not a whole-process memory measurement. Shadow maps and HUD buffers are additional.

The presets are Low 65%/512 shadows/optional effects off; Medium 80%/512; High 100%/1024; Ultra 100%/2048. Medium–Ultra enable clouds in supported daylight scenes and the water shader only in the pool scene. Low leaves the opaque water fallback visible and preserves the anime daylight palette. All presets use the standard shader. The settings menu, 30/60 targets and overlay are native-resolution, and the selection persists in validated app-private data. Explicit scale, cap and shadow-size options take precedence over the preset. With no preset, overrides or saved interactive preference, historical rendering and pacing remain in use. Settings do not intentionally modify the player or camera. The overlay reports GPU time, render-return interval and, when supplied by the driver, presentation frequency separately.

Adaptive scaling is **unavailable** (`AUTO N/A`). Its supplied policy has CPU tests, but it is not integrated or claimed to work: the static acceptance gate, robust reconfiguration and long-duration headroom evidence are incomplete. No dependency was added. [Khronos's render-pass guidance](https://docs.vulkan.org/samples/latest/samples/performance/render_passes/README.html) informed the combined output pass; [Khronos's timestamp guidance](https://docs.vulkan.org/samples/latest/samples/api/timestamp_queries/README.html) informed availability and valid-bit handling. Android's [frame-pacing guidance](https://developer.android.com/games/sdk/frame-pacing/) and [Vulkan extension guidance](https://developer.android.com/games/develop/vulkan/frame-pacing-extensions) were reviewed; no Swappy dependency was introduced.

## Galaxy M05: matched 60 FPS comparisons

The [interleaved plan and all 14 complete run records](evidence/m8q/benchmark-retry/runs.json) use one repeat, standard shading, fixed camera and phase, anime daylight, a 60 FPS target, and 300-sample windows after warm-up. `custom` rows isolate scale with 512 shadows and supported effects enabled; preset rows also change shadows and, for Low, effects. Each result is one run, not a median of repeated trials. The GPU stage timings are timestamp spans and can include scheduling; `wall` is the interval between application render returns and is **not presentation FPS**. PSS is a single sampled process total, not GPU-only memory. Battery temperature ended at 28.0°C and thermal status 0 in every run.

| Scene | Mode | Scale | Shadow | Clouds / water | GPU median / p95 ms | Render-return median / p95 ms | PSS KiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| pool | low (preset) | 65% | 512 | 0/0 | 7.926 / 8.427 | 16.653 / 18.090 | 89,903 |
| pool | medium (preset) | 80% | 512 | 1/1 | 14.184 / 14.723 | 16.595 / 18.172 | 98,688 |
| pool | high (preset) | 100% | 1024 | 1/1 | 15.415 / 16.023 | 16.588 / 17.866 | 117,515 |
| pool | ultra (preset) | 100% | 2048 | 1/1 | 15.417 / 15.970 | 16.605 / 18.090 | 142,350 |
| pool | custom (scale-only) | 65% | 512 | 1/1 | 10.095 / 10.619 | 16.613 / 18.177 | 94,594 |
| pool | custom (scale-only) | 80% | 512 | 1/1 | 14.203 / 14.703 | 16.587 / 17.908 | 99,988 |
| pool | custom (scale-only) | 100% | 512 | 1/1 | 15.124 / 15.917 | 16.518 / 17.941 | 112,735 |
| valley | low (preset) | 65% | 512 | 0/0 | 15.338 / 16.020 | 16.653 / 18.149 | 112,580 |
| valley | medium (preset) | 80% | 512 | 1/0 | 15.229 / 16.089 | 16.646 / 18.297 | 114,836 |
| valley | high (preset) | 100% | 1024 | 1/0 | 15.488 / 16.063 | 16.624 / 17.824 | 129,036 |
| valley | ultra (preset) | 100% | 2048 | 1/0 | 16.028 / 17.333 | 16.615 / 18.191 | 159,743 |
| valley | custom (scale-only) | 65% | 512 | 1/0 | 15.415 / 16.124 | 16.574 / 18.029 | 103,449 |
| valley | custom (scale-only) | 80% | 512 | 1/0 | 15.207 / 16.213 | 16.623 / 18.190 | 114,678 |
| valley | custom (scale-only) | 100% | 512 | 1/0 | 15.556 / 16.236 | 16.605 / 17.969 | 118,879 |

The scale-only pool GPU medians were 10.095, 14.203 and 15.124 ms at 65%, 80% and 100%; valley was 15.415, 15.207 and 15.556 ms. The very small valley differences and near-refresh GPU times do not establish a meaningful gain. Composite median cost in the pool was approximately 0.9–1.0 ms for the scaled cases; native direct has no separate composite pass. The app-return medians cluster near 16.6 ms regardless of some GPU changes, so they cannot establish GPU headroom or displayed cadence. The pool scene contains 9 scene draw items and 670 submitted scene triangles; the valley contains 68 and 39,296, before shadow and sky passes. These small scenes do not establish an open-world budget.

The runs used APK SHA-256 `50b1f16b4ed11548631907dd536d9640f1e16af5236c587b017acba64bc9d12e`. Subsequent builds added reserved space and reset handling for presentation timing samples and test-only failure hooks. The final APK was rebuilt and installed, but **all 14 comparisons were not rerun on that final hash**. The first attempted benchmark lost foreground before a complete window and was interrupted; [its record](evidence/m8q/benchmark/runs.json) is not counted.

## Short 30 FPS phone run and presentation timing

The final APK completed a [60.41-second Medium pool exploration run](evidence/m8q/short-soak-final-retry/soak.json), with app-private settings verified, synthetic bounded walking, thermal checks and matching local/installed APK hashes. Battery remained 28.0°C, thermal status 0; sampled PSS ranged 87,248–101,661 KiB. The six 300-frame GPU windows had medians 15.295–15.660 ms and p95 15.684–18.001 ms; render-return medians were 33.266–33.364 ms and p95 35.430–35.775 ms. Separate scene, shadow, composite, update, acquisition, fence, submission and present host-duration windows are in the JSON. An earlier [60-second run](evidence/m8q/short-soak/soak.json) used the preceding hash. The first attempt on the final APK stopped early because the harness read configuration before scale telemetry arrived; [the failure is recorded](evidence/m8q/short-soak-final/soak.json), and the corrected harness waits for both logs before verifying settings.

The final-build driver returned two complete `VK_GOOGLE_display_timing` windows: presentation-interval medians 33.289 and 33.289 ms (approximately 30.04 Hz), p95 33.372 and 33.793 ms. This is display-reported presentation timing, distinct from the app-return and GPU samples; it is not a compositor-independent guarantee of every visible frame. The 60-second result does **not** prove 15-minute thermal stability. A sensible initial experiment is Medium at 30 FPS, with Low as an alternate pool setting, but this is provisional until longer runs and the more demanding valley path are verified.

## User-run 900-second stress test

The user completed a [900.52-second run](evidence/m8q/user-soak-900/soak.json) on the same final APK. They intentionally changed the settings during the run: [device logs](evidence/m8q/user-soak-900/settings-events.json) show Medium/30 at startup, High at 25.1 seconds, Ultra at 26.0 seconds and Ultra/60 at 26.9 seconds after app boot. Thus approximately 14½ minutes exercised the pool at native scene resolution, 2048 shadows and a 60 FPS target; this was **not** a sustained Medium/30 test. The original harness reported `completed: true` for the duration but did not record these changes. The user confirmed the change, and the independently saved settings events document it.

Battery temperature stayed between 28°C and 29°C across 58 samples, with Android thermal status 0; sampled PSS ranged from 102,423 to 163,370 KiB. For the 174 complete timing windows collected at elapsed time 46.13 seconds or later, the GPU median of window medians was 15.501 ms and the individual-window p95 values ranged from 15.907 to 16.439 ms. Render-return median of medians was 16.659 ms, with individual-window p95 values from 17.793 to 18.945 ms. For 65 complete driver-reported presentation windows in the same period, the median of window medians was 16.644 ms (about 60.08 Hz), with p95 values from 16.665 to 16.698 ms; the largest reported presentation interval was 33.380 ms. These are window summaries, not pooled percentile calculations or a claim that every frame hit 60 FPS. The [first](evidence/m8q/user-soak-900/first.png) and [last](evidence/m8q/user-soak-900/last.png) captures show the app during the run.

The Ultra result is encouraging for this pool scene. It does not establish performance for every scene or the scaled lower presets, which use a separate composite pass; the short 60 FPS comparisons above show different behavior in the valley. The soak harness now records configuration events and labels subsequent timing windows with the active settings. Its `requested_settings_sustained` field is false if settings changed. The revised tracking logic passed three synthetic unit tests and a replay of the actual device logs, correctly labeling 177 wall-timing windows; it has not been run through another full device soak. [Updated tool checksums](evidence/m8q/soak-tool-sha256.txt).

## Visual and lifecycle evidence

Matched 1600×720 output screenshots were cropped to exclude system UI, with identical fixed camera and phase: [pool Low](evidence/m8q/presets/pool-low.png), [Medium](evidence/m8q/presets/pool-medium.png), [High](evidence/m8q/presets/pool-high.png), [Ultra](evidence/m8q/presets/pool-ultra.png); [valley Low](evidence/m8q/presets/valley-low.png), [Medium](evidence/m8q/presets/valley-medium.png), [High](evidence/m8q/presets/valley-high.png), [Ultra](evidence/m8q/presets/valley-ultra.png). The Low pool screenshot shows the fallback water and no clouds, while High shows enabled clouds and water. These are technical captures, not human visual approval. The [native menu screenshot](evidence/m8q/ui-smoke/menu.png) is from the preceding build; its controls were also exercised in the lifecycle-tested preceding build.

A preceding-build historical direct pool capture matched the existing M8B capture at all 960,000 cropped pixels, maximum channel difference zero ([comparison](evidence/m8q/historical-capture/comparison.json)). On the preceding APK, a synthetic Android pinch reached 2.000×, then a menu switch from Medium to Low retained that pose and zoom across five Home/return cycles, including one 30-second background interval, with the same process and effective 65% scale ([evidence](evidence/m8q/lifecycle/result.json)). This does not establish physical multitouch or both landscape orientations. The first earlier UI attempt failed with `Invalid HUD vertices`; the checked vertex capacity was increased from 4096 to 8192, followed by the successful menu and device checks and expanded CPU budget coverage.

## Linux checks

GCC Debug, GCC Release and Clang Debug passed 63/63 each; ASan/UBSan CPU passed 33/33 and the llvmpipe Vulkan selection passed 30/30. Full logs are in the [regression directory](evidence/m8q/regression/). The initial Clang command omitted its required `-C Debug` for the multi-configuration build and ran no tests; the corrected run is recorded separately. The supplied policy and synthetic tool tests passed. `BUILD_TESTING=OFF` built, and all compiled shaders passed `spirv-val --target-env vulkan1.1` on the final build. [Source checksums](evidence/m8q/source-sha256.txt).

Actual Vulkan readback on Intel Iris Xe and llvmpipe, with synchronization validation enabled, exercised 10×10, 13×13, 16×16 and 13×9 targets, asymmetric color samples, both frame-slot descriptors and a native HUD marker. The 16×16 forced-composite result matched direct output exactly in this controlled fixture. Seventeen injected failures after scaled image, memory, view, framebuffer, shader module, descriptor, sampler, layout and composite pipeline creation cleaned up and subsequent rendering passed ([Intel](evidence/m8q/regression/m8q-gpu-intel.log), [llvmpipe](evidence/m8q/regression/m8q-gpu-llvmpipe.log)). These checks do not establish all production reconfiguration failure behavior.

## Open acceptance work and limitations

- Physical current-build pinch, independent movement/run/jump, both landscape orientations, lock/unlock and user visual review are not verified. The synthetic pinch and automated Home tests are not physical interaction.
- A 900-second run was completed mostly at Ultra/60, as described above; a full 900 seconds without preset changes, repeat/interleaved selected pairs, High at 30 FPS and an architecture stress scene are incomplete. Only one short Medium/30 pool run is available.
- The scaled GPU fixture covers color, orientation samples and HUD, but does not yet separately read back scaled depth, shadow, sky, water and cutout behavior across both rotations or prove simultaneous two-slot lifetime under all resize transitions.
- Reconfiguration is bounded to changes but is **not transactional**: the old swapchain is destroyed before replacement is fully created. Although 17 individual new-owner cleanup failpoints pass, allocation failure during a live settings change can still leave the renderer without the old configuration. This remains a compatibility/failure-path blocker; do not mark the static quality gate passed.
- The 60 FPS test is a target rather than proof that every presentation meets it. The presentation timing extension yielded complete windows only in the longer 30 FPS run; short-run wall timings are not actual display FPS. User preferences are stored app-privately, but deliberate corruption testing and save-error behavior require further verification.
- Procedural artistic rendering, earlier assets, and historical benchmark controls remain in the code; the complete cross-platform/physical acceptance matrix remains open. Surface recovery does not handle device loss or Android process death.

## Reproduce

```sh
cmake --build build/debug -j 4
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug -L vulkan --output-on-failure
python3 tools/mobile/benchmark_m8q.py --adb "$HOME/Android/Sdk/platform-tools/adb" --repeats 1 --output /tmp/painter-m8q-benchmark
```

For a separate unattended 15-minute Medium/30 test with the final installed APK, keep the phone unlocked, connected and in PainterEngine's foreground. Leave the settings unchanged for a matched run; if they change, the harness records the changes and marks `requested_settings_sustained` false. The harness checks the installed/local APK hash, monitors battery and Android thermal severity, and stops on foreground loss, severe thermal status or battery temperature at least 40°C. Stop manually if the device is uncomfortable. It writes sanitized evidence to the selected new directory; it does not change system settings.

```sh
python3 tools/mobile/soak_android.py \
  --adb "$HOME/Android/Sdk/platform-tools/adb" \
  --output "$HOME/Downloads/PainterEngine-M8Q-soak-$(date +%Y%m%d-%H%M%S)" \
  --seconds 900 --scene pool --style anime --effects all \
  --quality medium --fps-cap 30 --explore on \
  --apk "$HOME/Downloads/PainterEngine-Mobile-Explore-debug.apk"
```
