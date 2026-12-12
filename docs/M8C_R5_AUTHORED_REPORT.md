# R5 authored-art pipeline — experimental and incomplete

The assignment requested a high-quality 3–5 m shoreline art study, replacement cliffs, decorated architecture, an underwater cluster and phone comparison. This iteration establishes a separate candidate with replacement leaf geometry/materials and artist-authored rock inputs, but **does not complete the requested art pass**. The player-facing results are still far below the private reference and have not been approved by the user.

## What changed

- Ran the supplied offline `test_pipeline.py`: four checks passed. Generated its three-material control GLB (960 triangles, three draws). It has not been displayed as a separate phone scene; opposite-side, grazing and 3× control comparisons remain open.
- A separate `jungle-r5-authored` GLB regenerates the existing R5 art add-on with continuous UVs and smooth normals in its leaf meshes. Width subdivisions were reduced from four to two to keep its per-leaf triangle count equal to the previous mesh. A first [procedural texture study](evidence/m8cr5-authored/close/jungle-r5-authored-ground.png) used the supplied generated textures. The final candidate replaces its broadleaf material with prior project artwork generated with AI and processed in Krita; the fern and flower materials remain procedural studies. The old and new leaf geometry, normals and material change together, so any visual difference cannot be attributed to UVs alone. The add-on still shares the fern material with aquatic blades; separating species is not done.
- Downloaded the two explicitly approved CC0 resources. Three original hand-painted rock meshes and their base-colour textures by rubberduck were imported in Blender 5.3, with editable [packed Blender source](../assets/art-source/m8c-r5/cc0-rocks.blend). Their loops and UVs were converted to y-up glTF coordinates. In the candidate they replace the previous procedural `r5_cliffs` mesh: three uniformly scaled instances form distant study shapes, and two smaller shoreline rocks use collision bounds calculated from their transformed vertices. The [branch texture](../assets/research/m8c-r5/stylized-branches.png) by FabinhoSC is retained as an unused research control. See [provenance and hashes](../assets/research/m8c-r5/PROVENANCE.md). The separate CC BY 3.0 rock-formation pack was not downloaded.
- R4/R5 controls and default launcher are retained. The new asset is included both in the APK and app-private staging; it uses R4 family water/interaction behavior. No water shader was edited. The existing temple pieces and collision remain in the candidate; the requested replacement architecture, foliage clumps, roots and underwater art were not authored here.

## Actual Galaxy images

[Old foliage control](evidence/m8cr5-authored/rock-close/jungle-r5-art-ground.png) and [candidate foliage](evidence/m8cr5-authored/rock-close/jungle-r5-authored-ground.png) were captured on the same final APK at Ultra, fixed phase 0, clear water and breeze. The same synthetic gestures were used, but movement is frame-rate dependent and the camera positions differ, so these are **not exact matched-pose comparisons**. In the candidate the leaves show more surface detail, but they are narrow and regular, flowers are small, the ground remains featureless and the scene is not a coherent finished hero study. [Close shoreline rock and foliage](evidence/m8cr5-authored/rock-detail/jungle-r5-authored-ground.png) shows one new rock; [spawn view](evidence/m8cr5-authored/rock-spawn/clear.png) shows the new distant silhouette. The far rock still reads as a large isolated boulder rather than the desired layered cliff, and its seams and contact need further inspection. Images are phone screenshots cropped to the game area, retaining the in-game HUD.

Original [R5 art spawn](evidence/m8cr5-authored/old/clear.png) and the [first UV-study spawn](evidence/m8cr5-authored/new/clear.png) were captured on an earlier APK and are historical; [Krita variant captures](evidence/m8cr5-authored/painted-close/results.json) precede the final rocks APK. The final iteration has not been inspected at 3×, from opposite sides in matched poses, through the temple passage, or with a matched underwater art control. No user artistic approval is claimed.

## Device and resource evidence

Final APK SHA-256 `1cfe1a7307b3b30832a286cc67cf80749f0a98211757c96685f0dd9a6eaf3b49` matched the installed package and `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`. The app-private staged scene SHA-256 `c52378996b7f33e2e6e40db3ffc06e94a935f0bb7b38da670f8c9aaf866c9672` matched the source GLB. A [synthetic phone walkthrough](evidence/m8cr5-authored/walk/result.json) entered water, logged impact, dived and resurfaced with rejected droplets disabled; 32°C battery and thermal status 0 at both checks. This does not prove the new rock collision, human gestures, quality changes or lifecycle recovery.

The offline active-scene audit reports 236 draw items and 232,540 submitted triangles for the old R5 art asset, versus 238 and 233,702 for the candidate; referenced RGBA8 mip-chain estimates are 39,189,488 and 46,178,968 bytes respectively. These are logical estimates from asset data, not Vulkan allocation or visible-triangle measurements. [Before audit](evidence/m8cr5-authored/before-audit.json), [after audit](evidence/m8cr5-authored/after-audit.json).

One short 300-frame phone window per preset on the final APK: Low GPU median/p95 **30.14/31.58 ms**, render-return interval **33.24/36.20 ms**, PSS **251,163 KiB**; Medium GPU **42.97/49.46 ms**, render-return interval **43.18/48.78 ms**, PSS **245,452 KiB**. Battery was 32°C and thermal status 0 at the start of each. PSS is a point sample; render-return intervals are not presentation FPS. Presets differ in scale and effects, and these single windows do not establish sustained performance. [Measurements](evidence/m8cr5-authored/benchmark/runs.json).

## Research, limitations and next work

The [rubberduck asset page](https://opengameart.org/content/handpainted-style-rocks) lists CC0, while the separate [rock formations](https://opengameart.org/node/84350) are CC BY 3.0. [FabinhoSC's branch texture](https://opengameart.org/content/stylized-branches-texture) is listed CC0. Search-indexed descriptions for the newer Comfee Mug video mention anime shading and compositing, but the full video was not reviewed here; no Blender compositor behavior is claimed to be implemented in Vulkan. Previously researched material workflows are recorded in [R2](M8C_R2_REPORT.md).

Outstanding: create truly art-directed shoreline plant and flower assets, replace the boulder backdrop with coherent sculpted cliffs and seams, rebuild the duplicated gate into one detailed grounded structure, author the underwater cluster, perform matched multi-angle/3× phone comparisons, verify new collision and lifecycle, and obtain user visual review. No full engine regression, desktop runtime test or 15-minute test was run. No M8D or main merge.

Rebuild candidate from the repository root after preparing the Blender rock source:

```bash
blender -b --factory-startup --python tools/art/m8cr5_prepare_cc0_rocks.py
python3 tools/art/m8cr5_authored_candidate.py
python3 tasks/r5_pipeline_code/compose.py --base assets/demo/m8c-r5/jungle-lake-r5.glb --addon build/r5-authored-candidate/addon.glb --output build/r5-authored-candidate/new-scene.glb
# Copy the new scene and generated r5_authored_obstacles.hpp to their registered paths.
PAINTER_PHONE_TESTS_ONLY=1 ANDROID_HOME="$HOME/Android/Sdk" JAVA_HOME="$HOME/.gradle/jdks/eclipse_adoptium-17-amd64-linux.2" bash scripts/package-android.sh
```

[Source checksums](evidence/m8cr5-authored/source-sha256.txt). Private references were inspected locally; they are excluded from Git and the APK.
