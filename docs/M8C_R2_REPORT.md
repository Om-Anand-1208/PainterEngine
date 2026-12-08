# M8C-R2 — anime material and lighting experiments

**Status: research and bounded technical experiments; artistic milestone incomplete.** No artistic acceptance is claimed. The rejected M8C corner was not extended, and no M8D work began. The private target board and the three source frames were inspected locally; they remain ignored and outside the APK and public Git. The [previous study](M8C_ART_REPORT.md) remains intact.

## Research: what was actually accessible

All five user-linked videos were opened on YouTube and their automatically generated transcripts were read. The transcripts can misrecognize node names; exact values or node links that are only shown on screen were not inferred. No paid project file, paid cloud pack, image from a video or restricted asset was purchased, downloaded or copied. Sources:

1. [Photorealistic textures to anime shaders](https://www.youtube.com/watch?v=5ajQHT6SIqM): the creator starts from base colour, simplifies the value distribution, maps values to chosen colors, adds a saturated accent, and uses diffuse lighting again so scene lights still affect the result. Wood and rock need different ramps; rock uses several close value steps. A fine object-space grain is suggested. We used the principle of a controlled, material-specific value-to-colour ramp, not the creator's exact node group, outline, or their paid files.
2. [Anime texture painting with nodes](https://www.youtube.com/watch?v=PzfxM1SX2LM): color ramps, noise and smooth Voronoi are combined to shape and gently distort brush-like clusters. This is a procedural authoring method; indiscriminate noise is not equivalent to intentional painting.
3. [3D painterly anime clouds](https://www.youtube.com/watch?v=sWtrenoC9eA): the creator builds a cloud silhouette from metaballs, simplifies the mesh, instances textured planes, transfers surface normals to those planes and shapes their transparency. Their described blend path is not directly equivalent to our MASK-only material support. The linked premade cloud pack is paid and was not acquired.
4. [Procedural anime grass breakdown](https://www.youtube.com/watch?v=h__VDiLJ1d0): separate terrain and grass layers, shaped masks, brush-like detail, color ramps and procedural variation are developed in Blender. The creator discusses both hand-painted input and procedural alternatives; the look depends on authored shape and tuning, not noise alone.
5. [Customizable anime world](https://www.youtube.com/watch?v=vwfZ20NyHhg): this is a Comfee Mug demonstration of a commercially offered Blender world shader, not a free tutorial asset. The creator describes mostly hand-painted layers for clouds, islands and distant land, independent placement/fading, a day/night control and neutralized directional lighting. We did not buy, use or reproduce the product; our two-layer study is an independent limited experiment.

The separately published [anime foliage workflow](https://trungduyng.substack.com/p/tutorial-blender-anime-foliage-pipeline) describes transferring canopy-shaped normals to leaf cards and authoring alpha-masked foliage. [GPU Gems' PCF explanation](https://developer.nvidia.com/gpugems/gpugems/part-ii-lighting-and-shadows/chapter-11-shadow-map-antialiasing) compares depths before averaging. [Blender's bake documentation](https://docs.blender.org/manual/en/5.0/render/cycles/baking.html) distinguishes material, AO and lighting passes. These ideas inform the experiments below; they do not establish artistic equivalence to the videos.

## Blender material bakes and matched comparisons

`tools/art/bake_anime_material.py` builds an editable Blender node graph, maps an authorized input's luminance through a material-specific color ramp and bakes the result with Cycles emission onto a UV plane. It does **not** bake direct sunlight. It is a deliberately simple independent approximation, not an exact reconstruction of the Eevee Shader-to-RGB workflow. The available local research inputs are ambientCG Rock001 and Poly Haven Tree Bark 03; source URLs, authors, license and original SHA-256 are recorded in [M7B provenance](M7B_PROVENANCE.md). Blender 5.3.0, Pillow 12.3.0 and NumPy were already installed. Re-running both Blender material bakes produced byte-identical PNGs in this environment. No new package or third-party asset was downloaded for R2.

The resulting [rock](../assets/art-source/m8c-r2/rock-anime.png) and [wood](../assets/art-source/m8c-r2/wood-anime.png) images preserve source structure, but still look predominantly photographic and lack deliberate painted strokes; the stone remains too granular. They are **research controls**, not approved game materials. [Editable Blender source files](../assets/art-source/m8c-r2/) and [input/output hashes](../assets/research/m8c-r2/material-controls/manifest.json) are included. Initial Blender PNG exports were rejected by the engine's existing PNG profile policy; the control generator explicitly re-encodes opaque RGB without metadata, under the repository's documented sRGB assumption. The initial rejection is not counted as a successful import.

Each of six controls uses the same chamfered mesh, UVs, camera and two fixed lights; only the base-colour image differs. Geometry equality is tested. These comparison sheets crop and label the actual Vulkan images uniformly; original uncropped files are alongside them:

- [Rock: original, existing engine stone, new Blender ramp](evidence/m8cr2/materials/rock-comparison.png)
- [Wood: original bark, existing engine bark, new Blender ramp](evidence/m8cr2/materials/wood-comparison.png)
- [Second sun, oblique rock](evidence/m8cr2/materials/rock-anime-bright-sun1-view1.png) and [wood](evidence/m8cr2/materials/wood-anime-bright-sun1-view1.png)

The Intel Iris Xe control renders used 1600×900, 1024 shadows, standard lit rendering, 1,024² images, and identical bright linear lighting (`ambient=(.30,.35,.40)`, `direct=(.68,.60,.48)`). Each control has one mesh, 28 triangles, 2,448 geometry bytes and 6,320,144 bytes reported texture-image allocation including the engine's fallback texture. No visual acceptance is inferred from this controlled comparison.

## Opt-in native shading and shadows

`--art anime` enables a small source-colour luminance remap in the existing standard lit or shadow GLSL pipeline; it preserves surface texture coordinates and uses the existing lighting and fog. It is not an implementation of Blender nodes and does not automatically turn a texture into hand-painted art. The options are documented here and in the README; the current `--help` usage text does not list them. `--shadow-filter pcf4` enables the supplied four-nearest-depth comparison filter with bilinear weights on the standard/anime shadow pipeline. It is opt-in and is not a physical soft-shadow model. The default is still standard art with hard shadows. MASK discard, shadow depth, non-shadowed water, legacy, painterly and hybrid paths remain separate. Vulkan specialization flags are stored through transactional scene-resource replacement and surface recovery.

- An [Intel hard-shadow historical capture](evidence/m8cr2/historical-identity.json) matched the previous M8C v2 frame at every pixel with both options disabled. A fixed-camera [standard](evidence/m8cr2/shader-standard/rock-raw.png) versus [anime](evidence/m8cr2/shader-anime/rock-raw.png) comparison changed [227,060 pixels](evidence/m8cr2/shader-comparison.json), maximum channel difference 12/255.
- On [Intel](evidence/m8cr2/shadow-intel.log) and [llvmpipe](evidence/m8cr2/shadow-llvmpipe.log), an actual GPU comparison observed 282 fractional pixels across sampled 512-shadow frames and 258 across 1024-shadow frames. Masked-caster shadow depth and interior receiver values passed at both sizes. The anime ramp's GPU gray sample matched a separate CPU calculation within 3/255. Separate moved-light and out-of-bounds PCF checks also passed. These tests do not exhaustively verify bias, acne, local-fit boundaries, every texel centre or every GPU.
- With both options enabled, actual production rendering survived one injected resource failure, a successful retry and a quality round trip while retaining the same WSI generation and identical restored frame on [Intel](evidence/m8cr2/transaction-intel.log) and [llvmpipe](evidence/m8cr2/transaction-llvmpipe.log). Other failure points remain covered by the previous M8Q suite but were not individually repeated with these flags.

## Foliage, distant layers and new stone study

The supplied original flat-normal and volume-normal sprig controls were generated and imported unchanged. They have the same 160 cards, 320 triangles, texture, cutoff, geometry and ordinary mip policy; only vertex normals differ. Actual Intel captures cover four cardinal directions, two distances and two sun directions for [flat](evidence/m8cr2/foliage/flat/) and [volume](evidence/m8cr2/foliage/volume/) normals. The [per-view numerical differences](evidence/m8cr2/foliage/comparison.json) range from 5,127 to 88,120 pixels. The shader still flips normals on back faces; no general MASK or normal behavior was changed. These clustered cards do not form a convincing botanical plant, and continuous camera motion, mirrored instances and separate volume-normal foliage shading remain unverified.

The original [two-layer backdrop](../assets/research/m8c-r2/backdrop/layered-backdrop.glb) was rendered with [existing procedural clouds](evidence/m8cr2/backdrop/layered-backdrop.png) and [procedural clouds off](evidence/m8cr2/backdrop-no-procedural/layered-backdrop.png). It uses two world-space MASK cards, two draws and four triangles. The resulting simple vector-like silhouettes are visibly not the desired painterly background; card edges, limited viewing volume and motion/parallax remain unresolved. No speedup over procedural clouds was measured. The experiment is not in the Android APK and no paid layer was copied.

A new [Blender-authored segment script](../tools/art/build_m8cr2_segment.py) creates staggered bevelled stone courses and multiple real relief motifs, smart-unwraps the joined mesh, and bakes base colour and AO separately to the same UV layout. An 18% bounded AO factor is folded into linear base colour; no sunlight or normal/roughness/occlusion texture slots are baked into runtime material inputs. The restricted importer loaded the normalized [base-only](../assets/research/m8c-r2/segment/segment-base.glb) and [bounded-AO](../assets/research/m8c-r2/segment/segment.glb) variants. The source Blender file and individual baked maps remain in [art sources](../assets/art-source/m8c-r2/). Blender's original embedded PNG metadata was rejected; normalization re-encodes the referenced image to untagged RGB. The old tagged bytes remain unused in the GLB binary, so this research export is not size-optimized.

Actual Vulkan captures with the same geometry and UVs: [base, sun 0](evidence/m8cr2/segment/base-sun0-view0.png), [AO, sun 0](evidence/m8cr2/segment/ao-sun0-view0.png), [base, sun 1 oblique](evidence/m8cr2/segment/base-sun1-view1.png), [AO, sun 1 oblique](evidence/m8cr2/segment/ao-sun1-view1.png). The [pixel difference](evidence/m8cr2/segment/comparison.json) has maximum 31/255. The segment still has obvious gaps, repeated geometric motifs, rough shadows and a coarse photographic surface; bake seam/margin quality and double-darkening are not accepted. The segment is research-only and is not in the APK. This is not the requested finished environment.

## Galaxy M05 short measurements

The APK, including the six research material controls, was built and installed over wireless ADB. APK SHA-256 `86d4cece33af57d758ff888aa7bdb48f0f198c0b63f281e0caab539f0e47d102`; the same APK is in `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`. Its [private-reference name and exact-file hash audit](evidence/m8cr2/apk-private-audit.json) found no target frames or board. One benchmark attempt was [interrupted](evidence/m8cr2/mobile-benchmark/runs.json) by wireless disconnection before a valid window; the separate [retry](evidence/m8cr2/mobile-benchmark-retry/runs.json) completed nine interleaved 300-frame cases. No 15-minute test was run.

| Isolated control | GPU median / p95 ms | Render-return median / p95 ms | Sampled PSS KiB |
| --- | ---: | ---: | ---: |
| Rock raw, Medium, hard | 10.241 / 10.799 | 33.252 / 35.125 | 105,726 |
| Rock current, Medium, hard | 10.241 / 10.887 | 33.297 / 35.156 | 104,968 |
| Rock baked, Medium, hard | 10.220 / 10.806 | 33.275 / 35.157 | 111,736 |
| Wood raw, Medium, hard | 10.224 / 10.840 | 33.297 / 35.320 | 113,530 |
| Wood current, Medium, hard | 10.212 / 10.832 | 33.247 / 35.192 | 107,593 |
| Wood baked, Medium, hard | 10.220 / 10.851 | 33.224 / 35.581 | 106,501 |
| Rock raw, Medium, anime shader, hard | 10.424 / 10.983 | 33.244 / 35.028 | 107,894 |
| Rock raw, Medium, standard shader, PCF4 | 10.601 / 11.250 | 33.335 / 34.898 | 113,288 |
| Rock raw, Low, standard shader, hard | 4.636 / 5.197 | 33.273 / 35.125 | 102,172 |

Medium cases used identical geometry, camera, fixed phase, 80% internal scale, 512 shadow map, clouds enabled and 30 FPS target. Low used 65% scale and disabled clouds, so it does not isolate scale. The one matched PCF4 case is approximately 0.36 ms above the one hard case in median GPU span, and anime tone approximately 0.18 ms above it; a single short run is not a reliable whole-scene or sustained-cost estimate. GPU spans include scheduling, and render-return intervals are not presentation FPS. Battery temperature was 30°C and thermal status 0 during the retry. Actual Android screenshots were captured for the [rock controls and raw wood](evidence/m8cr2/mobile-captures-retry/) and remaining [wood controls](evidence/m8cr2/mobile-captures-completion/). One screenshot attempt returned incomplete image data; the completed captures were obtained on a later connection.

On the same APK, a [synthetic lifecycle test](evidence/m8cr2/mobile-lifecycle/result.json) passed pinch, preset changes, five Home/return cycles and 30 seconds in the background while preserving the recorded pose, zoom, preference and selected settings. The user physically confirmed movement, RUN, JUMP, pinch, a quality change while zoomed and lock/unlock in the existing pool with anime tone and PCF4 enabled. This is functional feedback, not visual art approval. Forced device loss, physical testing of every historical mode, full rotated numerical checks and sustained tests remain open.

## Regression and reproduction

The supplied five R2 Python tests passed. An early draft of the anime GPU test selected the wrong fixture material and failed; after correcting the fixture index, its numerical checks passed. GCC [Debug](evidence/m8cr2/regression/debug.log), [Release](evidence/m8cr2/regression/release.log) and [Clang Debug](evidence/m8cr2/regression/clang.log) each passed 70/70; the [llvmpipe Vulkan selection](evidence/m8cr2/regression/llvmpipe.log) and [ASan/UBSan CPU selection](evidence/m8cr2/regression/sanitize.log) each passed 35/35. `BUILD_TESTING=OFF` built and all Android shaders passed Vulkan 1.1 SPIR-V validation. The first no-test build command used a nonexistent build-directory name and failed; the corrected `build/final-no-tests` command passed. The full suites preceded the final addition of moved-light and out-of-bounds assertions to the new PCF test; those assertions were subsequently rerun successfully on both GPUs in the dedicated logs above. The default historical capture is pixel-identical. [Source and artifact checksums](evidence/m8cr2/source-sha256.txt).

```bash
python3 tasks/m8c_r2_code/test_r2.py
python3 tasks/m8c_r2_code/foliage_normals.py --output /tmp/m8c-r2-foliage
blender -b --factory-startup --threads 4 --python tools/art/bake_anime_material.py -- research/m7b/inputs/Rock001_1K-JPG_Color.jpg /tmp/rock-anime.png rock
blender -b --factory-startup --threads 4 --python tools/art/build_m8cr2_segment.py -- /tmp/m8cr2-segment
python3 tools/art/m8cr2_normalize_glb.py /tmp/m8cr2-segment/segment.glb /tmp/m8cr2-segment/segment-normalized.glb
python3 tests/m8cr2_assets.py
cmake --build build/debug -j 4
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
./build/debug/painter_engine --asset assets/research/m8c-r2/material-controls/rock-raw.glb --lighting shadow --art anime --shadow-filter pcf4 --courtyard-view eye
```

The isolated studies do not satisfy the requested convincing 8–15 m art environment, production-grade foliage, layered painted skies, seam-free stone acceptance or long-term low-end performance budgets. Further work needs deliberate art direction, better authored botanical and architectural source assets, valid UV/bake seams, real movement review and an integrated composition before any approval or world expansion.
