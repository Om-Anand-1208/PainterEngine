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

The latest APK, SHA-256 `c8e591cfebc41c8f645204ed43a8af2a0c6499bdf1bd6e4101bb1dc7d7ec158d`, was installed on the Galaxy and copied to `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`. The [phone-side package inspection](evidence/m8cr4/water-style-apk-audit.log) confirmed its hash, the three texture filenames and absence of private-reference filenames; it is not a proof about all possible derivative content. The [entry-ring video test](evidence/m8cr4/water-ring-phone/result.json) recorded the trigger and captured frames, but the ring was not unambiguously distinguishable in the inspected stills, so its appearance with the new textures still needs human review. To choose one of the four R4 looks with a USB-connected phone, replace `clear` below with `jade`, `bright`, or `legacy`:

```bash
"$HOME/Android/Sdk/platform-tools/adb" -d shell am force-stop org.painterengine.mobile
"$HOME/Android/Sdk/platform-tools/adb" -d shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene jungle-r4 --es painter_run interactive --es painter_explore on --es painter_water_style clear
```

The Android launcher continues to open the older default scene; the R4 scene is currently an explicit test scene. Native UI selection and per-biome assignment are not implemented. Underwater refraction, accurate splash physics, animation quality and artistic approval remain open. No private reference files were deliberately added to the APK or repository. [Source checksums](evidence/m8cr4/water-source-sha256.txt) record the files changed for this iteration.
