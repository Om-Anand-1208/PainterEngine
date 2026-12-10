# M8C-R5 art continuation — experimental, incomplete

The user directed that current controls are for visual inspection, with gameplay to follow after the visual target is reached. The priority is the visual composition and its fidelity to the private anime-fantasy references. The final scene still falls substantially short and the art pass is **not complete or approved**.

## Implemented and observed

The supplied add-on was regenerated and composed against the exact R5 asset, retaining R5's binary prefix, transforms and one water mesh. A separate `jungle-r5-art` Android scene is now packaged, explicitly staged to app-private storage and recognized by the R4 water family. The default scene and R5 control remain separate. No water shader was changed.

The first supplied phone build failed with `Asset bounds cannot fit the camera clipping range`: its backdrop exceeded the generic fit guard even though the scene requests an explicit eye view. The art scene's explicit eye view now skips generic fitting; the existing 120 m far plane remains. The [first attempt](evidence/m8cr5-art/initial-art/result.json) failed and the [subsequent attempt](evidence/m8cr5-art/fit-art/result.json) rendered.

The [refined generator](../tools/art/m8cr5_art_refine.py) adapts the supplied original kit: six wider, lower backdrop formations replace seven tall masses; new lake-facing masonry wings, ornamental diamonds, vine leaves, foreground plant placements, taller supported gate piers and a stepped beam were added. Temple collisions are generated from the same solid boxes. Existing tree placement and collisions remain. The add-on includes folded leaf/fern/flower geometry and submerged blocks from the supplied kit. These are simple procedural shapes and materials; no Blender sculpting, painted bespoke textures or new external assets were produced. The generated scene has 13 plant sites, 127 additional temple collision boxes and seven add-on draw meshes with 13,086 triangles; this is not the total scene draw or submitted triangle count. [Generated statistics](evidence/m8cr5-art/visual-stats.json) and [collision boxes](evidence/m8cr5-art/visual-collision.json).

The [matched control and candidate](evidence/m8cr5-art/visual-comparison.png) were rendered on the Galaxy M05 from the same spawn and final APK, with fixed phase 0, Medium, clear water and breeze. Original phone screenshots: [R5 control](evidence/m8cr5-art/visual-control/clear.png), [art candidate](evidence/m8cr5-art/visual-art/clear.png), [underwater](evidence/m8cr5-art/visual-walk/underwater.png). The comparison sheet is resized/labeled; individual images are device screenshots cropped to the game area. Camera metadata from the capture harness: feet `(0, 0.6591, 12)`, eye `(0, 2.3091, 12)`, yaw 0, zoom 1, vertical FOV 52 degrees.

Visual evaluation against the private board: the beam and gate are more visible, but the sanctuary remains small and geometrically simple; the mountains still read as artificial faceted masses, tree crowns remain repetitive and underwater blocks and vegetation are sparse. The foliage and architecture lack the intentional painted detail, layered depth and richness in the target. Shoreline and underwater still lack genuine transparency/refraction. The candidate is a starting point, not completion of the requested environment. No visual approval has been received.

## Phone results

The final APK SHA-256 is `8e73f3b921f79208248bd522e0d5cc9b73b4a4ebf4f8c3b9a7ced1ce63366d72`; the installed package and Downloads copy matched. App-private staged GLB SHA-256 `273fc71d2128b7f72a5b42d56485d046718a51ea72a3c55dec8366f502d861da` matched the composed source. [Synthetic phone walk](evidence/m8cr5-art/visual-walk/result.json) logged entry, impact, dive and resurfacing with rejected droplets disabled; battery 29°C and Android thermal status 0 at start/end. This does not replace human gesture or visual inspection.

Short final-APK measurements: one 300-frame window each, same spawn, scene, 30 FPS cap, default preset differences. Low GPU median/p95 **31.13/32.56 ms**, render-return wall median/p95 **33.21/34.92 ms**, PSS **237,556 KiB**. Medium GPU median/p95 **44.39/50.69 ms**, wall median/p95 **44.59/49.96 ms**, PSS **234,193 KiB**. Battery was 29°C and thermal status 0 at the start of each sample. PSS is a point sample; wall intervals are not measured presentation FPS. No long thermal or 15-minute test was performed. [Raw measurements](evidence/m8cr5-art/visual-benchmark/runs.json). An earlier art revision has separate [historical measurements](evidence/m8cr5-art/benchmark/runs.json).

Not verified on the final build: physical pinch/run/jump and lock/unlock, both orientations, quality changes in water, all water styles and wind variants, temple passage collision, close and grazing views, 3× zoom, opposite shore, moving flicker, actual image allocation totals, full regression and end-user artistic approval. Runtime tests performed in this continuation were on the Galaxy; desktop work was authoring, asset audit, cross-compilation and packaging. The 127 boxes and rear wall/terrain intersections need a deliberate collision and contact review before relying on passage behavior.

## Reproduction and provenance

```bash
python3 tools/art/m8cr5_art_refine.py --output build/r5-art-new
python3 tasks/r5_art_code/compose.py --base assets/demo/m8c-r5/jungle-lake-r5.glb --addon build/r5-art-new/r5-art-addon.glb --output build/r5-art-new/scene.glb
# Copy the generated scene and matching obstacle header to the registered paths before rebuilding.
PAINTER_PHONE_TESTS_ONLY=1 ANDROID_HOME="$HOME/Android/Sdk" JAVA_HOME="$HOME/.gradle/jdks/eclipse_adoptium-17-amd64-linux.2" bash scripts/package-android.sh
"$HOME/Android/Sdk/platform-tools/adb" -d shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene jungle-r5-art --es painter_run interactive --es painter_explore on --es painter_water_style clear --es painter_wind breeze
```

The add-on and its textures originate from the supplied code and existing PainterEngine helpers; existing R5 source materials keep their recorded provenance. No third-party assets or system packages were downloaded. Private reference frames were inspected locally and excluded from Git and APK. [Source checksums](evidence/m8cr5-art/source-sha256.txt). No M8D or main merge.
