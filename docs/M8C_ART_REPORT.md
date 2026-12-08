# M8C art-first — material and monument study

**Status: incomplete; no artistic acceptance.** The private target board and all three source frames were inspected locally before work. The old Oasis blockout is rejected. This checkpoint explores a new stone and monument, but it is not the requested playable art environment and remains far below the target's richness. No user approval is claimed, and M8D has not started. The private references were inspected in temporary local storage and were not added to the worktree or APK staging. The original archive is no longer present at its supplied Downloads path, so a later side-by-side reinspection would need the references restored locally.

## What was actually built and inspected

The supplied deterministic `test_art.py` passed, and the supplied control, neutral-cavity and microrelief GLBs were generated and imported in the production Vulkan application. Matched fixed-camera captures: [control](evidence/m8c-art/controls/hero-control.png), [neutral](evidence/m8c-art/controls/hero-neutral.png), [microrelief](evidence/m8c-art/controls/hero-micro.png). The microrelief reads better but is a flat plaque with masonry gaps, not the target.

An original [hero generator](../tools/art/m8c_hero.py) creates a separate 4.45 m-high monument with real wedge-block arches, layered frame, irregular courses and raised radial wheel. Its textures are derived from the separately licensed [CC0 sandstone research control](../assets/research/m8c-polyhaven/PROVENANCE.md), not from a reference image. The retained [v1 capture](evidence/m8c-art/hero-v1/hero-v1.png) has an overly dark recess; [v2](evidence/m8c-art/hero-v2/hero-v2.png) lightens it and reduces relief depth. V2 has 5,832 triangles, three submitted mesh draws, a 1,024² RGB source per material, and is the optional phone study. The later [v4](evidence/m8c-art/hero-v4/hero-v4.png) adds individual border ornaments but still appears repetitive and mechanical, so it was not selected for the phone preview.

Blender 5.3.0 was run in background on [an original low-poly plane and sculptural wheel](../tools/art/bake_m8c_panel.py), with Cycles at 16 CPU samples. It produced separate [AO](../assets/art-source/m8c/panel-ao.png) and [diffuse-colour](../assets/art-source/m8c/panel-diffuse.png) maps and an editable [authoring file](../assets/art-source/m8c/panel-authoring.blend). The [v3 experiment](evidence/m8c-art/hero-v3/hero-v3.png) applies the AO to a separate plane; it has an obvious rectangular seam and doubled shading and is **rejected**. V2 does not use the AO. Krita, GIMP and Inkscape are installed but were not used. Blender's [Cycles baking documentation](https://docs.blender.org/manual/en/5.0/render/cycles/baking.html) describes independent AO and colour bakes; this experiment did not complete a production-quality high-to-low bake.

### Actual Vulkan visual comparisons

The original controls and all four hero iterations were rendered in PainterEngine, not in Blender. In addition, production swapchain readbacks of v2 were captured on Intel Iris Xe and llvmpipe using `m8c_hero_gpu`: 1600×900, one fixed asset, 1024 shadow map, standard shading, static camera and two directional lights, with Vulkan validation enabled. The first-person-height camera was `(0, 1.65, 7.5)` looking at `(0, 2.1, 0)`; the oblique camera was `(3.6, 1.65, 5.8)` looking at `(0, 2.0, 0)`. Normal FOV was 52° and the detail capture used 28°. PNGs are unretouched BGRA-to-RGB readbacks.

| | Frontal | Oblique | Detail, 28° |
| --- | --- | --- | --- |
| Sun 0, Intel | [image](evidence/m8c-art/hero-v2-views/sun0-view0.png) | [image](evidence/m8c-art/hero-v2-views/sun0-view1.png) | [image](evidence/m8c-art/hero-v2-views/sun0-view2.png) |
| Sun 1, Intel | [image](evidence/m8c-art/hero-v2-views/sun1-view0.png) | [image](evidence/m8c-art/hero-v2-views/sun1-view1.png) | [image](evidence/m8c-art/hero-v2-views/sun1-view2.png) |
| Sun 0, llvmpipe | [image](evidence/m8c-art/hero-v2-llvmpipe/sun0-view0.png) | [image](evidence/m8c-art/hero-v2-llvmpipe/sun0-view1.png) | [image](evidence/m8c-art/hero-v2-llvmpipe/sun0-view2.png) |
| Sun 1, llvmpipe | [image](evidence/m8c-art/hero-v2-llvmpipe/sun1-view0.png) | [image](evidence/m8c-art/hero-v2-llvmpipe/sun1-view1.png) | [image](evidence/m8c-art/hero-v2-llvmpipe/sun1-view2.png) |

Directions were `(-0.5, 0.85, 0.45)` and `(0.6, 0.8, 0.45)` before normalization. The two Intel frontal readbacks differ in 165,921 pixels (maximum channel difference 106); [numerical record](evidence/m8c-art/hero-v2-views/lighting-comparison.json). The captures show readable real relief and lighting differences, but heavy shadow edges, repetitive diamond shapes, a simple rectangular silhouette and limited carvings. Compared with the privately inspected target, masonry variation and carving density remain much too low, and the material does not yet have the intended intentional painted character. More hand-authored sculpting, irregular joint work, a carefully aligned high-to-low cavity bake and painting are needed before constructing the final art corner. No pixel similarity or automated artistic score was used.

## Rejected corner experiment

A separate original [corner generator](../tools/art/m8c_corner.py) was tried with new paving, offset arches, a horizontal water mesh and hand-drawn leaf and flower cards. It does not reuse the rejected Oasis blockout. The [actual Vulkan capture](evidence/m8c-art/corner-first/m8c-corner-first.png) shows the result still resembles a sparse platform: the foreground leaves are repetitive, the flowers read poorly, the distant forms are simple and there is no waterfall. This experimental 9-draw, 9,626-triangle GLB is preserved as [research](../assets/research/m8c-prototypes/corner-first.glb), **not included in the APK**, and is not a playable environment. The water surface passed the existing horizontal-water validation during this capture, but no full water or navigation acceptance is implied. Better authored architectural assets, botanical shapes and composition are still needed.

## Android preview and limitations

The experimental `m8c-hero-study` intent alias packages only v2 as an isolated **non-explorable** study. Previous scene aliases and the existing first-person, quality and transaction code remain in place. This is not the `art-ruins` environment, does not supply a walkable floor or collision data, and does not represent the requested composition, foliage, flowers, waterfalls or layered world. APK SHA-256 `c04cef2b6283418cc1b50a5518e6538ca1a5a46a23717dc40c6042adb2c49526`. The debug APK was built offline with existing dependencies, passed signature/alignment/structural audits, and a package-name audit found no private target-board or source-frame filenames. The 1K original research JPG is not packaged separately. The APK is copied to `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`.

The APK was installed over wireless ADB on the Galaxy M05. Two 300-frame Low/30 and two Medium/30 runs of **only the hero study** were captured with a fixed camera and phase. The [Low](evidence/m8c-art/mobile-captures/low.png) and [Medium](evidence/m8c-art/mobile-captures/medium.png) screenshots are actual app output cropped to exclude system bars. Both show the same incomplete geometric study; this is not a claim that a finished environment retains artistic identity.

| Preset / repeat | Effective scene scale | GPU median / p95 ms | Render-return median / p95 ms | Sampled PSS KiB |
| --- | ---: | ---: | ---: | ---: |
| Low 1 | 65% | 11.805 / 12.334 | 33.274 / 35.240 | 137,298 |
| Medium 1 | 80% | 20.820 / 21.347 | 33.261 / 35.544 | 142,998 |
| Medium 2 | 80% | 20.836 / 21.405 | 33.265 / 35.416 | 134,301 |
| Low 2 | 65% | 11.777 / 12.382 | 33.284 / 35.043 | 133,855 |

All four windows ran at thermal status 0 and 32–33°C battery temperature. These are short, interleaved snapshots with the same hero/camera, not sustained results or actual presentation FPS; no complete display-timing window was returned. Low disabled clouds while Medium enabled them, in addition to their differing scale. The GPU spans include scheduling and do not isolate material cost. V2's desktop texture-image allocation was 18,952,208 bytes and shadow-map allocation 9,469,952 bytes; those are not total device memory. The scene uses three submitted meshes, 5,832 triangles and 1K colour images; duplicated app staging and driver costs are reflected only indirectly in sampled PSS. Exact telemetry and APK hash are in [benchmark evidence](evidence/m8c-art/mobile-benchmark/runs.json). After these captures wireless ADB disconnected, so the new APK's surface-recovery run is pending; earlier M8Q recovery verification does not prove it for this APK. No human touch/motion or artistic review was obtained for the new study.

M8Q's historical 900-second run remains historical; no 15-minute test was run for this assignment. AUTO remains unavailable. Forced Android candidate OOM, numerical rotated readbacks, and the outstanding M8Q sustained checks remain open.

## Human visual checklist

No category has user approval. The following statuses record only what can be judged from the new study:

| Category | Status | Evidence/limitation |
| --- | --- | --- |
| Intricate architectural carvings | NEEDS WORK | Repetition and simple sun-wheel shapes lack the reference's sculptural density. |
| Natural stone | NEEDS WORK | CC0-derived structure is present but the painted material and silhouette remain too uniform. |
| Vibrant anime colours | NEEDS WORK | Study is muted and lacks a complete colour composition. |
| Recognizable painted foliage | NEEDS WORK | A separate corner prototype has new leaf cards, but their repeated silhouettes need work. |
| Convincing flowers and waterfalls | NEEDS WORK | The separate corner prototype has simple flowers but no waterfall, and its flowers are not convincing. |
| Warm sunlight and cool shadows | NEEDS WORK | Two directions tested; shadows remain harsh. |
| Layered environmental depth | NEEDS WORK | A separate prototype has offset arches, but still reads as an empty platform. |
| Quality during movement and zoom | NOT REVIEWED | Fixed views only; 28° detail is not motion review. |
| Low/Medium artistic identity | NOT REVIEWED | The isolated study rendered on both presets, but the requested environment does not exist. |

## Regression results

GCC Debug passed [67/67](evidence/m8c-art/regression/ctest-debug.log), and llvmpipe Vulkan passed [33/33](evidence/m8c-art/regression/ctest-llvmpipe.log). GCC Release and Clang Debug each passed 67/67 in the immediately preceding full runs; after the corner prototype was added, the targeted asset regeneration test was rerun on the current source. [ASan/UBSan CPU](evidence/m8c-art/regression/ctest-sanitize.log) passed 34/34. A `BUILD_TESTING=OFF` build and Vulkan 1.1 SPIR-V validation passed. The tests verify reproducibility, finite normalized normals, winding, valid indices, and real Vulkan loading; they do not certify art quality or the unfinished Android lifecycle path.

## Reproduction and provenance

```bash
python3 tasks/m8c_art_code/test_art.py
python3 tasks/m8c_art_code/hero_panel.py --output /tmp/painter-hero
python3 tests/m8c_hero_assets.py
python3 tools/art/m8c_hero.py --output /tmp/hero-v2.glb --iteration 2
blender -b --factory-startup --threads 4 --python tools/art/bake_m8c_panel.py -- /tmp/painter-m8c-blender
cmake --build build/debug --target m8c_hero_gpu -j 4
VK_LAYER_VALIDATE_SYNC=1 ./build/debug/m8c_hero_gpu /tmp/hero-v2.glb /tmp/painter-m8c-readback
```

The source JPEG was retrieved with the user's permission. Its author, license, SHA-256 and transformations are in [provenance](../assets/research/m8c-polyhaven/PROVENANCE.md). Blender 5.3.0, Pillow 12.3.0 and NumPy 2.5.5 were used. The asset and source checksums are recorded in [checksums](evidence/m8c-art/source-sha256.txt). No runtime dependency was added. Google [mobile material guidance](https://developer.android.com/games/optimize/materials) warns that layered transparent rendering can raise overdraw costs; no new foliage renderer was added in this study. [meshoptimizer](https://github.com/zeux/meshoptimizer) was researched, but no dependency was imported.
