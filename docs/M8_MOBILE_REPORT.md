# M8 mobile — first Android Vulkan build

**Status: experimental; device and lifecycle acceptance incomplete.** Android is now the primary product target. This checkpoint uses the existing PainterEngine Vulkan renderer and SDL3 platform layer; it does not introduce a second engine or gameplay. M7B v6 and M8A visual limitations remain open. The phone was used only after the user authorized APK installation and short tests. No claim of human artistic approval is made.

## Device and pre-install inventory

Before installation, read-only ADB queries identified a Samsung Galaxy M05 (SM-M055F), Android 16/API 36, `arm64-v8a`, `armeabi-v7a` and `armeabi`. The reported GPU is Mali-G52 MC2 with Vulkan 1.3.278 and driver `v1.r49p1-03bet0.81aa25ce0823e2a388e210190c1e4e16`. The active display was 720×1600 at 60 Hz; landscape application surface measured 1600×720. `MemTotal` was 3,741,052 KiB and the point-in-time `MemAvailable` 1,074,792 KiB; these are system memory figures, not a usable GPU memory budget. The initial battery reading was 28.0°C and Android thermal status 0. Temperature and available memory vary over time.

`vkjson` reported ASTC LDR and ETC2 features, a 16,384-pixel maximum 2D image dimension, 256 push-constant bytes, 65,536-byte uniform-buffer range, one queue family with 64 timestamp-valid bits, and a 76.923 ns timestamp period. It reported `VK_KHR_swapchain`, `VK_EXT_swapchain_maintenance1` and 130 other device extensions. Compressed formats are capabilities only: this engine still uploads uncompressed textures. [Sanitized hardware and extension list](evidence/m8-mobile/device-capabilities.json); the collector saves no serial, unique IDs or raw system dumps. The system-reported instance validation-layer list was empty; the debug-signed APK uses a Release native build and did not run Vulkan validation on Android.

The host already had Android SDK platform 35, build tools 35.0.0, NDK 28.2.13676358, Android Studio JDK, host glslang, CMake and Ninja. The user separately approved source downloads: [SDL 3.4.22](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.22), SHA-256 `60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427` matched the upstream release; [libpng 1.6.59](https://github.com/pnggroup/libpng/releases/tag/v1.6.59), downloaded source archive SHA-256 `2540302a1844ad2b2b501977abecfa850f265f97b78f065a712ab4074a89f5b5`. The libpng archive hash is recorded for reproduction, not independently verified against a published checksum. SDL uses the zlib license, libpng its libpng license, GLM MIT, and NDK components their respective licenses. No system package was installed.

## Build and implementation

The APK builds `libmain.so` from the existing renderer as an Android shared library and uses the matching SDL 3.4.22 Android Java implementation. Asset staging is restricted to twelve SPIR-V shaders and four original GLBs, copied to app-private storage; no network or external-storage permission is requested. The `temple` test preset actually uses the existing M7A ruined courtyard as a classical-architecture control; it is not a new temple asset. The arch, v6 tree, M7A courtyard and M8A valley passed the production GLB importer, and all twelve shaders passed Vulkan 1.1 SPIR-V validation.

The installed arm64 debug-signed APK is `build/android-package/PainterEngine-mobile-debug.apk`, 6,268,870 bytes; SHA-256 `d979ddbc9c006a2e2bb254a81922e829dabdddc357f774f0ae6ba428c28d0e49`. The debug key remains under the ignored local build directory; the APK and key are not committed. `apksigner verify`, `zipalign -c -P 16 4` and the supplied structural APK audit passed. `libmain.so`, `libSDL3.so` and `libc++_shared.so` were arm64 ELF with 16,384-byte load alignment. This is a test package, not a Play release.

The installed SDK's cached Gradle setup could not assemble offline: Gradle 8.14.3 with the available JDK 25 failed on an unsupported class-file version, and the Gradle 9.7.1 attempts lacked cached Kotlin dependencies. The actual APK was instead built offline with the installed `javac`, `d8`, `aapt2`, `zipalign` and `apksigner`; it uses the SDL activity source from the approved matching release. No extra Gradle dependencies were downloaded. See [configure script](../scripts/configure-android.sh) and [package script](../scripts/package-android.sh).

On Android, the left touch area supplies analog movement and the right supplies look deltas; touch emulation of mouse events is disabled. Touch is cancelled on focus/lifecycle/size changes and SDL lifecycle event watches suppress rendering while backgrounded. Swapchain surface loss exits with an explicit Android log message requesting restart; automatic device/surface reconstruction remains unimplemented. Desktop input remains on its previous path. Android uses the reported surface transform to pre-rotate the camera projection; an initial actual phone capture exposed a sideways image, and a subsequent aspect-ratio adjustment was verified on the phone. The viewport remains the actual swapchain size and is not dynamically scaled. See [Android pre-rotation guidance](https://developer.android.com/games/optimize/vulkan-prerotation).

GPU timing uses the existing Vulkan timestamp query pool, with bounded 300-sample reporting windows. On Android benchmark runs the acquire semaphore is waited at top-of-pipe before the first timestamp: an earlier control that waited later yielded about 16.47 ms for a simple arch because image-acquisition wait contaminated the interval, while the corrected control measured 1.19 ms; wall intervals stayed about 16.66 ms. The synchronization change also changes when shadow work may start, so comparisons use the corrected path consistently. Timestamp spans can include GPU scheduling/synchronization effects and are not display FPS. Wall values are successful render-return intervals, not measured display presentation times.

## Verification and visual evidence

The supplied host C++ touch/statistics tests and four Python tool tests passed. The supplied Java staging test passed using Android Studio's bundled JDK. A Linux baseline before changes passed 56/56. After the changes GCC Debug, GCC Release and Clang Debug each passed 57/57; the CPU ASan/UBSan selection passed 29/29. [Debug](evidence/m8-mobile/ctest-debug.log), [Release](evidence/m8-mobile/ctest-release.log), [Clang](evidence/m8-mobile/ctest-clang.log), [sanitizers](evidence/m8-mobile/ctest-sanitize.log). The new CPU test checks touch ownership, cancellation, dead zone, bounded statistics and analog camera speed; Release builds compile ordinary `assert` checks out. The llvmpipe Vulkan subset passed 28/28, the Linux `BUILD_TESTING=OFF` build succeeded, and all generated shaders passed Vulkan 1.1 validation. Linux [native Wayland](evidence/m8-mobile/linux-wayland-summary.log) and [host XWayland](evidence/m8-mobile/linux-lifecycle.log) lifecycle checks completed; the prior separate nested-XWayland issue is not claimed resolved.

The phone actually rendered the four original scene controls. [Arch](evidence/m8-mobile/short-final/arch-lit-512-off-standard.png), [v6 tree](evidence/m8-mobile/short-final/tree-shadow-512-daylight-standard.png), [M7A architecture](evidence/m8-mobile/short-final/temple-shadow-512-daylight-standard.png) and [M8A valley](evidence/m8-mobile/short-final/valley-shadow-512-daylight-standard.png) are actual device screenshots, cropped to remove the Android status and navigation areas. Screenshot colors are not display-calibrated. The shots show working cutouts, sky and shadows but do not prove pixel-identical desktop rendering or continuous human visual quality.

## Short matched device measurements

Each configuration was run three times in interleaved passes. Each full reported window contains 300 successful render-return intervals or GPU timestamp spans after warmup. The table reports the median of the three window medians and the range of their independent p95 values; it does not pool or average percentiles. All cases use 1600×720, ordinary mips and fixed camera presets. Lit rows have no shadow map. The `temple` preset is the M7A ruined courtyard control described above.

| Scene | Light / shadow | Atmosphere | Material | Wall median; p95 range (ms) | GPU median; p95 range (ms) |
| --- | --- | --- | --- | ---: | ---: |
| arch | lit | off | standard | 16.63; 17.77–17.92 | 1.21; 1.68–1.79 |
| arch | shadow 1024 | off | standard | 16.66; 17.73–18.18 | 2.13; 2.61–2.64 |
| arch | shadow 512 | daylight | hybrid | 16.65; 18.14–18.31 | 6.68; 6.88–7.12 |
| arch | shadow 512 | daylight | painterly | 16.64; 17.30–17.51 | 9.92; 10.06–10.49 |
| arch | shadow 512 | daylight | standard | 16.64; 18.12–18.34 | 6.16; 6.55–6.64 |
| arch | shadow 512 | off | standard | 16.64; 17.92–18.18 | 1.72; 2.12–2.20 |
| temple | lit | off | standard | 16.66; 17.63–18.01 | 2.38; 2.89–2.98 |
| temple | shadow 1024 | off | standard | 16.66; 18.06–18.22 | 3.93; 4.40–4.54 |
| temple | shadow 512 | daylight | hybrid | 16.65; 17.35–18.07 | 9.76; 10.31–10.35 |
| temple | shadow 512 | daylight | painterly | 16.65; 17.43–17.50 | 14.61; 14.87–15.01 |
| temple | shadow 512 | daylight | standard | 16.65; 17.46–17.76 | 8.45; 8.94–9.18 |
| temple | shadow 512 | off | standard | 16.66; 18.00–18.13 | 3.67; 4.12–4.23 |
| tree | lit | off | standard | 16.65; 17.89–18.03 | 3.36; 3.78–3.90 |
| tree | shadow 1024 | off | standard | 16.65; 18.26–18.68 | 6.73; 7.25–7.33 |
| tree | shadow 512 | daylight | hybrid | 16.65; 17.36–17.41 | 11.64; 11.99–12.19 |
| tree | shadow 512 | daylight | painterly | 16.68; 17.72–17.92 | 14.78; 15.33–15.37 |
| tree | shadow 512 | daylight | standard | 16.64; 17.35–17.56 | 10.09; 10.60–10.75 |
| tree | shadow 512 | off | standard | 16.72; 18.45–18.60 | 5.17; 5.70–5.80 |
| valley | lit | off | standard | 16.66; 17.52–17.70 | 14.85; 15.06–15.11 |
| valley | shadow 1024 | off | standard | 16.67; 17.70–17.80 | 14.89; 15.24–15.30 |
| valley | shadow 512 | daylight | hybrid | 16.61; 17.58–17.77 | 16.07; 17.20–17.38 |
| valley | shadow 512 | daylight | painterly | 39.01; 39.64–39.75 | 38.94; 39.19–39.43 |
| valley | shadow 512 | daylight | standard | 16.67; 17.70–17.91 | 14.98; 15.34–15.38 |
| valley | shadow 512 | off | standard | 16.68; 17.45–17.56 | 14.85; 15.13–15.20 |

[All summarized controls](evidence/m8-mobile/all-short-summary.json), [54 primary run records](evidence/m8-mobile/short-final/short-runs.json) plus [18 additional material runs](evidence/m8-mobile/extra-art/short-runs.json), and the [cropped comparison sheet](evidence/m8-mobile/short-comparison-contact.png) record the details. The first harness attempt timed out because it counted retained log records while Android rotated the log buffer; the harness was corrected to identify launch records by epoch. [Failure record](evidence/m8-mobile/short-harness-failure/short-failure.txt). Across these short runs battery readings ranged from 29°C to 31°C and thermal status stayed at 0. PSS values in the run records are point-in-time startup samples, not peak process or GPU usage.

## Startup and process memory

Android ActivityManager returned `WaitTime` values of 146 ms (arch), 107 ms (tree), 99 ms (M7A architecture), and 98 ms (valley). These are activity-launch wait times, not first rendered frame or cold-start guarantees. Point-in-time process PSS measured after surface creation was respectively 100,477, 110,158, 103,927 and 123,404 KiB. The app-owned staged assets used 2,939 KiB of private storage. These are individual samples, not peaks or GPU allocation sizes. [Launch and PSS records](evidence/m8-mobile/startup.json).

## Lifecycle and partial sustained run

Automated touch injection changed 837,165 image pixels against a zero-change stationary control. While Home was active no new wall summaries appeared. Returning to the app resumed rendering through a new process and native boot after Vulkan surface loss; this is a restart, not seamless recovery. [Touch and lifecycle evidence](evidence/m8-mobile/touch/touch-lifecycle.json), [surface-loss log](evidence/m8-mobile/touch/surface-loss.log). Human touch controls, lock/unlock and repeated lifecycle recovery remain unverified.

The requested 900-second monitored valley run was stopped early to save the user's remaining usage. Its last recorded sample was at 375.7 seconds; the maximum recorded battery temperature was 32.0°C and maximum thermal status 0. It did not complete the 15-minute acceptance test, and the partial data cannot establish sustained thermal performance. [Partial run and 300-frame windows](evidence/m8-mobile/soak/soak.json).

## Provisional budget and priorities

For a provisional 30 fps target the total frame budget is 33.33 ms. Aim for a GPU p95 below roughly 20–25 ms to leave headroom; this is a planning target, not an observed guarantee. The valley painterly GPU p95 of 39.19–39.43 ms exceeds the entire 30 fps budget in the measured short runs. Prefer the standard or hybrid modes on this device until the painterly path is optimized. Investigate full-screen atmosphere cost, foliage overdraw, shadow cost and draw batching, then test lower resolution, LOD and supported ASTC/ETC2 compression as future work. A pair of 512² D32 shadow maps has 2 MiB logical depth storage versus 8 MiB at 1024², excluding allocation overhead; actual GPU allocations were not measured.

## Remaining limitations

Complete the 15-minute safe-thermal run, seamless surface/device recovery, physical input and lifecycle checks, Android Vulkan validation, first-frame and peak GPU-memory measurements, and testing on more devices. These results do not establish human visual acceptance, reliable Android lifecycle acceptance or release readiness. No M8B work was started.
