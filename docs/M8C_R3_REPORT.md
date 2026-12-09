# M8C-R3 — anime jungle lake and material studies

**Status: experimental, not artistically accepted.** The user redirected the earlier courtyard toward a larger jungle and lake. This build is a playable study, not the detailed reference-quality world requested. The baseline was `f3543b2c81419ad7ae4e9dae43c2945361c96119` on `m7b-cutout-foliage`. Previous assets and rendering modes remain available. No M8D or 15-minute stress test was started.

## Reference and authoring workflow

All 14 local reference videos were sampled at three frames each, not watched in full. Four decoded locally; ten HEVC videos required user-approved standalone FFmpeg in the ignored build cache. No system package was installed. Private videos, the supplied board and three frames are not project assets and must stay out of Git and the APK. The [APK audit](evidence/m8cr3/apk-private-audit.json) checks supplied private-image hashes and names and video-type filenames; it cannot prove that arbitrary derivative imagery is unrecognizable.

Mountain, leaf and water image sources were AI-generated for this study, then processed using installed Krita and GIMP; they are not represented as human-painted. The curved broadleaf model was assembled in Blender and its glTF material normalized for the existing MASK/double-sided importer. Editable `.kra`, `.xcf` and `.blend` sources are retained. The scene uses prior v6 trees, a CC0 sky and other licensed inputs; it is not wholly original art. An unused sprig looked too photographic and remains a diagnostic. See [provenance](../assets/research/m8c-r3/PROVENANCE.md).

## Playable environment and water

[The deterministic generator](../tools/art/m8cr3_jungle_lake.py) creates an approximately 38 × 38 metre bounded environment with a sand-edged elliptical lake, raised mountain ring, 27 existing v6 trees, 16 newly modelled broadleaf plants and three groups of partial ruins. The scene has 173 instances; one Intel Vulkan run reported 13 unique meshes, 33,326 vertices, 59,760 indices, 1,705,384 bytes of geometry and 46,897,360 bytes of texture-image allocation including sky. Allocations are device-specific and unique indices exclude repeated instance submissions. The GLB SHA-256 is `2b2293fa47960d4b7f90dc1aa8e3d880e3542e3377d81caecede78124e4925de`.

The water uses a GIMP-processed texture, slow surface-attached motion, an approximate bounded lake mist and an entry ripple. On Android a kinematic controller enables entering, swimming, **DIVE**, and resurfacing with **UP** or **SURF**. The underwater view tints the scene and renders the water underside. This is not fluid simulation: buoyancy is simplified; refraction, convincing dynamic waves, particle splashes, underwater flora and swimming animation are absent. Collision uses height queries and conservative obstacle boxes, not a complete physics world.

Actual output: [Galaxy shore](evidence/m8cr3/mobile-jungle-swim-reconnected/shore.png), [surface](evidence/m8cr3/mobile-jungle-swim-reconnected/surface.png), [underwater](evidence/m8cr3/mobile-jungle-swim-reconnected/underwater.png), [Intel scene](evidence/m8cr3/jungle-final-above/jungle-lake.png) and [Intel underwater](evidence/m8cr3/jungle-final-underwater/jungle-lake.png). These screenshots are evidence, not visual approval. Terrain and vegetation remain repetitive and sparse at close range; mountains are simplified, the water and underwater view are flat, ruins lack detailed ornamentation, lighting lacks the expressive depth of the reference, and the assets do not yet form the requested consistently anime-painted identity. Further art direction and user review are necessary.

## Materials and provenance

The user authorized three CC0 research downloads. Their source pages, creator credits, exact hashes, colour-profile treatment, transformations and limits on known provenance are recorded in [M8C-R3 provenance](../assets/research/m8c-r3/PROVENANCE.md). The rock creator says two images are painted over their own photos but does not say which; the sky provider does not state whether AI was used. No claim is made that these inputs are original PainterEngine work, or that the sky is verified human-painted. The two original foreground-leaf and flower drawings and courtyard geometry were authored for this experiment. Prior assets and modes remain present.

The supplied [soft-quadrant abstraction prototype](../tasks/m8c_r3_code/paint_material.py) was executed, then copied to `tools/art/m8cr3/paint_material.py`. It performs periodic local variance-weighted smoothing in linear light and material-specific value mapping; it is neither the anisotropic method of [Kyprianidis et al.](https://www.kyprianidis.com/p/pg2009/index.html) nor a copy of Comfee Mug's Blender graph. Seven supplied material tests and four supplied mapping tests passed. Existing approved Poly Haven sandstone and bark images were processed at scale 1 and strength 0.6; manifests preserve inputs and output hashes. The sandstone's fine grain is reduced but its surface still reads photographic at close range; very thin cracks can be diminished. Wood grain remains repetitive. A new Blender 5.3 Cycles R2-style ramp bake of the same sandstone supplies a valid same-source R2 control.

Nine [matched-control GLBs](../assets/research/m8c-r3/controls/) use identical geometry, UVs and camera, with only base colour changed. Actual Intel Vulkan readbacks cover two light directions and three fixed views, including an oblique and zoomed view. Full frames, logs and comparison sheets are in [material-controls](evidence/m8cr3/material-controls/): [stone comparison](evidence/m8cr3/material-controls/stone-comparison.png), [wood comparison](evidence/m8cr3/material-controls/wood-comparison.png). The dark CC0 rock control has larger visibly painted cracks but does not resemble the target's warm sandstone; the candidate was selected for a few loose rocks, not substituted onto the whole wall. These fixed views do not establish tiled-repeat quality or continuity during walking, and do not replace artistic review. The GPU control images were rendered from raw material inputs, with no reference pixels used.

## Opt-in panorama

`--sky-panorama PATH` loads a PNG with 2:1 dimensions (the alpha channel is ignored) and at most 2048 pixels width. It uses the existing sRGB texture upload and mip path, repeat U, clamp V, a separate sky fragment and pipeline layout, seam-aware longitude derivatives, and the existing camera uniform. Its texture/descriptor are owned by the renderer's existing long-lived texture manager, outside replaceable swapchain scene resources. The panoramic image is background colour, not a light or irradiance source. The analytic sky remains the default for historical Linux assets; the new Android jungle scene opts into the painted sky. When a panorama is active, the panorama shader does not draw the analytic shader's procedural cloud layer; both paths use the existing bounded analytic fog horizon.

The user-approved CC0 source is a genuine 4096×2048 equirectangular PNG. [The preparation script](../tools/art/m8cr3_prepare_sky.py) downsamples to 2048×1024 and blends a 32-pixel band at the longitude seam in linear light: in the final image the first and last columns are equal. A full uncompressed RGBA mip chain contains 11,184,812 bytes across 12 levels before device-specific alignment. Device support for sRGB mip blits is checked by the existing texture system. [Intel](evidence/m8cr3/sky-intel.log) and [llvmpipe](evidence/m8cr3/sky-llvmpipe.log) production-renderer GPU readbacks passed known cardinal directions, the two sides of the seam, translation invariance, center direction under zoom, injected candidate allocation failure, stable WSI, and successful quality retry. The synthetic image does not prove every latitude, pole, mip seam, surface rotation or camera path; no exhaustive yaw/pitch sweep or hardware-independent proof is claimed. The old disabled-path M8C v2 frame was [pixel-identical](evidence/m8cr3/historical-identity.json) to its archived reference.

## Device results and regression

The Galaxy M05 received the debug APK, SHA-256 `5b29fcf16dbbad211b89d52589b189474b775590b96ccd5cbfed5679a418e24b`, also saved as `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`. A [synthetic input test](evidence/m8cr3/mobile-jungle-swim-reconnected/result.json) entered the lake, registered underwater state after DIVE and resurfaced with UP. Battery temperature was 32°C and Android thermal status 0 at both checks. An earlier attempt reached underwater but lost wireless ADB before the screenshot and resurfacing check; it is not counted as a complete pass. Physical touch, quality changes and lock/unlock were confirmed on the **previous** courtyard APK, not this lake build. Human testing of this build is pending unless subsequently recorded here.

GCC Debug and GCC Release passed **73/73** each ([Debug](evidence/m8cr3/regression-final-debug.log), [Release](evidence/m8cr3/regression-final-release.log)). Production GPU readbacks on [Intel Iris Xe](evidence/m8cr3/lake-gpu-intel.log) and [llvmpipe](evidence/m8cr3/lake-gpu-llvmpipe.log) passed lake/water checks including depth, animation and underwater; the CPU test covers entry, dive, surface, bed and exit. The existing Clang Debug configuration passed [70/70](evidence/m8cr3/regression-final-clang.log); its older test registration did not include the three new cases. Earlier R3 sanitizer regressions are retained as historical logs. The no-tests build and Android SPIR-V validation passed. These checks do not establish complete lifecycle, collision, all-camera visual quality or performance on the new scene.

The earlier [short phone comparison](evidence/m8cr3/mobile-benchmark-before-feedback/runs.json) measured the **earlier courtyard**, not this larger lake. No sustained thermal or numeric performance claim is made for the new scene; the user deprioritized optimization and prohibited a 15-minute run. Lifecycle and quality switching in water need targeted testing. Previous feedback is recorded below and does not constitute acceptance of the new art.

Reproduce the new asset and build (Android toolchain, SDL3 and prior dependencies must already be available):

```bash
python3 tools/art/m8cr3_jungle_lake.py
cmake --build build/debug -j 4
ctest --test-dir build/debug --output-on-failure
ANDROID_HOME="$HOME/Android/Sdk" bash scripts/package-android.sh
python3 tools/mobile/verify_jungle_swim.py --adb /path/to/adb-wrapper --output /tmp/lake-test
```

## User directions received during this run

This is a record of user direction, not a statement that every request has reached artistic acceptance. Network addresses and other device identifiers are intentionally omitted.

1. The user confirmed that the M8C-R3 task package should be executed and approved downloading the three proposed CC0 research inputs.
2. After checking the first courtyard, the user said movement, look, RUN/JUMP, pinch, quality switching and lock/unlock worked on that build. They liked the sandstone direction but reported passing through some stone, floating sandstone, unattractive water, a bush that looked acceptable from far away but star-shaped from above, and foreground leaves that did not suit the scene.
3. The user then changed the composition direction: create a **much larger** area with surrounding mountains, dense jungle, a lake in front, fog over the lake, a little sand around it and scattered ruins.
4. The user asked to study the videos in the parent reference folder and use installed Krita, GIMP and Blender to create/edit textures and models, then bring them back into the engine. They explicitly prioritized visuals over optimization for now.
5. The user clarified that every world element should have an anime-painted look matching the video direction, rather than a photorealistic look.
6. The user requested work on entering and diving into water, the underwater view, splashes and water physics. A bounded first prototype is being tested; it is not a complete fluid simulation.
7. The user asked for their directions and changes in this run to be documented in the report.

The user also approved a local FFmpeg download for decoding the HEVC reference videos. No system package was installed, and the private reference media were not included in Git or the APK.
