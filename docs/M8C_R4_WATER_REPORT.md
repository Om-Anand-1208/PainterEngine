# M8C-R4 — terrain-specific water material studies

The user liked all three generated concepts and wants different water looks for different environments. This iteration makes them available as **manual material choices in the current R4 lake**; it does not create new terrain or automatically assign water by biome. The user previously liked the circular entry ring and rejected the droplet effect: the ring remains and the rejected droplet rendering has been removed. The three concepts remain review studies, not user-approved in-engine art.

| Style | Intended direction | Phone capture |
| --- | --- | --- |
| `clear` | Clear turquoise jungle shallows; default for the R4 scene | [clear](evidence/m8cr4/water-style-phone-final/clear.png) |
| `jade` | Greener, brushier forest water | [jade](evidence/m8cr4/water-style-phone-final/jade.png) |
| `bright` | Cleaner cyan highlights for coastal water | [bright](evidence/m8cr4/water-style-phone-final/bright.png) |
| `legacy` | The previous R4 water, retained as a control | [legacy](evidence/m8cr4/water-style-phone-final/legacy.png) |

The [source concepts and exact AI-generation prompts](../assets/research/m8c-r4/water-options/README.md) are retained. `tools/art/m8cr4_water_textures.py` resizes them to 1024², strips colour metadata and blends opposite edges in linear light. A small phone-native PNG test decoded each prepared file and measured **0** maximum channel difference between opposite borders ([log](evidence/m8cr4/water-seams-phone.log)); this does not guarantee an invisible seam under mip filtering, movement or every camera angle. The Vulkan path loads the selected sRGB material as an explicit R4 override and applies a slow periodic UV offset while water effects are enabled. Historical materials stay available. The shader remains opaque: the painted appearance of a bottom is not actual underwater visibility or refraction. Water, motion and shoreline remain experimental.

All four images above were captured on the Galaxy M05 with the same scene, spawn camera, lighting, Medium quality and fixed phase; the [capture result](evidence/m8cr4/water-style-phone-final/result.json) records first-frame and selected-style events. Battery was 33°C at start and 32°C at end, thermal status 0 at both checks. The [phone walkthrough](evidence/m8cr4/water-style-walk/result.json) confirmed entry, ring trigger, no rejected droplet event, underwater transition and resurfacing at 32–33°C and thermal status 0. These are synthetic input and screenshot checks, not proof of physical gesture quality or a numerical GPU readback. No desktop tests were run following the user's phone-only instruction; no final full engine regression or sustained performance test was run. Earlier R4 figures remain historical in [the R4 report](M8C_R4_REPORT.md).

The prior material-study APK, SHA-256 `c8e591cfebc41c8f645204ed43a8af2a0c6499bdf1bd6e4101bb1dc7d7ec158d`, was installed on the Galaxy and copied to `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`. The [phone-side package inspection](evidence/m8cr4/water-style-apk-audit.log) confirmed its hash, the three texture filenames and absence of private-reference filenames; it is not a proof about all possible derivative content. The [entry-ring video test](evidence/m8cr4/water-ring-phone/result.json) recorded the trigger and captured frames, but the ring was not unambiguously distinguishable in those inspected stills. The newer impact/wind APK and its evidence are recorded below. To choose one of the four R4 looks with a USB-connected phone, replace `clear` below with `jade`, `bright`, or `legacy`:

```bash
"$HOME/Android/Sdk/platform-tools/adb" -d shell am force-stop org.painterengine.mobile
"$HOME/Android/Sdk/platform-tools/adb" -d shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene jungle-r4 --es painter_run interactive --es painter_explore on --es painter_water_style clear
```

The Android launcher continues to open the older default scene; the R4 scene is currently an explicit test scene. Native UI selection and per-biome assignment are not implemented. Underwater refraction, accurate splash physics, animation quality and artistic approval remain open. No private reference files were deliberately added to the APK or repository. [Source checksums](evidence/m8cr4/water-source-sha256.txt) record the files changed for this iteration.

## Impact-responsive ripples and wind follow-up

The next user direction was to make impact ripples respond to how water is struck, add wind and other water movement, and keep the anime treatment while retaining believable water behaviour. The rejected splash droplets remain disabled. The new production-path controller in `src/platform/mobile/water_interaction.hpp` emits at most four short-lived rings for shoreline entry, wading and swimming strokes. Entry strength combines horizontal movement and downward speed, clamped to a bounded range; gentle and fast-impact fixture cases produced strengths **0.24** and **0.72**. Rings originate at the character's feet and expand with age, with brightness and decay scaled by strength. This is a lightweight visual heuristic, not a fluid solver, body buoyancy model or physically calibrated splash simulation. Rings can overlap and old rings are reused after expiry.

The R4 shader now uses a scene-configured horizontal wind direction, strength and phase to animate directional bands, subtle surface-normal variation and drifting painted colour clusters. `calm`, `breeze` and `windy` are available through `--lake-wind` on the native executable and `painter_wind` on Android; the R4 Android default is `breeze`. Wind is a deterministic scene parameter, not live weather or measured environmental input. Calm-to-windy captures used identical scene, camera, lighting, quality, water style and phase setup on the Galaxy M05. The phone-side image comparison found **60,348 changed pixels** and **2.86 mean RGB levels of absolute difference** in a fixed water-region comparison. This proves a small rendered change, not a GPU readback or wind-physics accuracy. The difference is subtle in still captures; visible wind response and the look of the rings remain under user review.

| Evidence | Result |
| --- | --- |
| [Wind calm/breeze/windy phone captures](evidence/m8cr4/wind-phone/) | All three R4 variants rendered and logged the expected settings at 1600 × 600 crop size; battery 34°C and Android thermal status 0 at start/end. |
| [Wind image comparison](evidence/m8cr4/wind-image-difference-phone.log) | Phone-rendered calm/windy screenshots compared in a fixed water region: 60,348 pixels changed; mean absolute RGB delta 2.85768. |
| [Impact/wade/stroke controller check](evidence/m8cr4/water-interaction-phone.log) | ARM64 binary executed on Galaxy M05; location, strength scaling, wading, strokes, underwater suppression, reset and uniform offsets passed. |
| [Production APK lake walkthrough](evidence/m8cr4/water-motion-walk-retry/result.json) | Phone input entered the water, logged an impact ring, confirmed rejected droplets disabled, then dived and resurfaced. Battery 34°C and thermal status 0 at both checks. |
| [Installed APK hash](evidence/m8cr4/water-motion-apk-device-sha256.txt) | Matches APK in the build directory and `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`: `dcd92a44329978a9c4d02397518562e6b5b25a6a8f6cb6b09befbc1635e8eaae`. |

No 15-minute run or desktop tests were performed. The user requested that testing remain on the phone; this follow-up used short phone captures and phone-executed ARM64 checks. No complete engine regression suite was run. This feature adds no GPU timestamp or presentation-rate measurement. Vulkan shader compilation and Android packaging succeeded in the build step, but that is not a full regression result. Existing earlier performance measurements are historical and are not measurements of this build. The first phone walkthrough attempt was interrupted before its result; the subsequent complete retry is the passing evidence above.

The APK was reinstalled on the Galaxy and its installed-package SHA-256 was checked against the build output and Downloads copy. APK listing inspection found no private reference filenames. [Follow-up source checksums](evidence/m8cr4/water-motion-source-sha256.txt) record the staged implementation. The user was asked to review whether stronger impacts make visibly stronger rings and whether wind motion reads clearly; this visual acceptance remains pending.

```bash
# Native scene wind variants
./build/debug/painter_engine --asset assets/demo/m8c-r4/jungle-lake-r4.glb --lake-wind calm
./build/debug/painter_engine --asset assets/demo/m8c-r4/jungle-lake-r4.glb --lake-wind breeze
./build/debug/painter_engine --asset assets/demo/m8c-r4/jungle-lake-r4.glb --lake-wind windy

# Android R4 scene and wind variant
"$HOME/Android/Sdk/platform-tools/adb" -d shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene jungle-r4 --es painter_run interactive --es painter_explore on --es painter_wind windy
```
