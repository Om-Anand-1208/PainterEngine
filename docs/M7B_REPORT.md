> Historical initial M7B research report: statements below about MASK, double-sided rejection and the foliage lab describe that earlier checkpoint. They are superseded by [M7B MASK report](M7B_MASK_REPORT.md) and [foliage report](M7B_FOLIAGE_REPORT.md).

# M7B material and vegetation research

**Status: incomplete; visual review pending.** Research-only stone, bark and opaque vegetation controls run in the existing renderer. The old stone assets and M7A generator/GLBs are preserved. MASK and double-sided materials remain unsupported, foliage-shadow holes have not been verified numerically, and the foliage atlas and continuous-motion review are incomplete. None of the new appearance is user-approved. M8 and gameplay have not started.

## Baseline and provenance

Before edits the 106-entry M7A manifest verified and Debug passed 30/30. All seven M7A GLBs still match their original hashes. The current old manifest understandably no longer matches the intentionally changed CMake/test files. The historical diagnostic stone is retained; its non-geological, densely repeated ellipses explain its camouflage-like close appearance. The existing Vulkan sampling and depth algorithms were not changed.

Official, CC0 research inputs are ambientCG [Rock001](https://ambientcg.com/view?id=Rock001), Poly Haven [Tree Bark 03](https://polyhaven.com/a/tree_bark_03), and its [Tree Stump 01](https://polyhaven.com/a/tree_stump_01) model. The official [ambientCG license](https://docs.ambientcg.com/license/) and [Poly Haven license](https://polyhaven.com/license) were checked on 6 December 2026. Details, creator where known, exact downloads, SHA-256s, map dimensions and transformation assumptions are in [M7B_PROVENANCE.md](M7B_PROVENANCE.md). CC0 inputs are available in `research/m7b/inputs/`; generated controls and evidence are included for reproducible research. Private reference videos and extracted reference frames are excluded from the repository. CC0 inputs and derivatives are **not approved as shipping assets** under the original-only release rule.

Both color JPEGs lack an embedded ICC profile; the offline tool requires the explicit `--assume-srgb` flag and the assumption is recorded, rather than silently converting an unknown ICC profile. Unknown embedded ICC profiles and unsupported alpha images are rejected. This is not independent proof of the original images' color spaces. Pillow 12.3.0 and NumPy 2.5.5 were already installed; neither is a runtime engine dependency. No system package was installed.

## M7B.1 — material experiments

`tools/assets/stylize_material.py` resizes a source in sRGB space, applies periodic edge-aware smoothing, multiscale color quantization, and for the fragmented variant blends samples along the local luminance-gradient tangent. A separate weathered candidate weights a muted green tint toward dark areas and one vertical portion of the texture. These are deterministic offline operations, not runtime screen filters. They preserve the source signal but do not yet produce strong, confidently painterly brush marks. The moss control is a texture experiment; its placement is not aware of real architecture exposure. No exact reference match is claimed.

Identical M7A geometry, camera, light and 1280×720 extent were used for [old diagnostic](evidence/m7b/old-close.png), [raw rock](evidence/m7b/raw-close.png), [soft](evidence/m7b/soft-close.png), [fragmented](evidence/m7b/fragmented-close.png) and [weathered/moss](evidence/m7b/moss-close.png) close views; the [contact sheet](evidence/m7b/stone-contact.png) includes old, raw, soft and moss. [512 soft](evidence/m7b/soft-close.png) and [1024 soft](evidence/m7b/soft-1024-close.png) are matched as well. Overview and grazing images for each are in the local evidence directory. Comparison of [raw bark](evidence/m7b/vegetation-bark-raw-close.png) and [soft bark](evidence/m7b/vegetation-close.png) uses the same generated geometry and camera. A genuine far view and a continuous motion comparison were not captured; the available viewpoint samples do not establish temporal stability.

The raw/soft alternatives read more like mineral stone than the old random spots, but are dark, repetitive and visually similar to each other at the tested view. The selected private reference-video frame has lighter sunlit architecture, greater depth and atmospheric contrast; the small candidate scene does not reproduce that composition or reference complexity. These observations are qualitative and are not acceptance. The source videos and extracted private frame are not part of the release or Git evidence.

The periodic filter wraps at the image boundary but does **not** guarantee seamless textures. Mean opposite-edge absolute RGB mismatch at 512 was 15.72 bytes raw, 10.32 soft and 10.56 moss; the latest fragmented and all other settings/hashes are in [stylizer.jsonl](evidence/m7b/stylizer.jsonl). Some visible repetition and seams remain. Controlled 512 and 1024 outputs exist; there is no 2048 control.

## M7B.2 — geometry and renderer investigation

`tools/assets/generate_m7b_vegetation.py` uses seed 714 to create original tapered trunk segments, seven-sided branch tubes and overlapping thick opaque diamond/lance leaves, along with a segmented vine, leaf meshes, low moss blocks and an upright wood beam. It adds these to a **separate** overgrown courtyard GLB; the original M7A scene is unchanged. `generate_m7b_components.py` exports separate `tree.glb`, `vine.glb`, `moss.glb` and `wood_beam.glb`. The first sparse-tree candidate was revised once; its captures are preserved in `docs/evidence/m7b/vegetation-first/`. The current [overview](evidence/m7b/vegetation-overview.png), [close](evidence/m7b/vegetation-close.png), and [grazing](evidence/m7b/vegetation-grazing.png) are actual renderer output. The canopy still reads as a sparse, polygonal sapling; leaves, vine and moss are rudimentary, and the wood beam is not a finished authored timber asset. No generated foliage atlas is supplied.

The CC0 [stump reference capture](evidence/m7b/stump-control-overview.png) is a comparison control, not original kit geometry. To fit the existing restricted importer, its source glTF was converted to an opaque base-colour-only GLB: normal/roughness maps and double-sided behavior were omitted, so this is not a faithful representation of the source asset.

The importer explicitly rejects `MASK`, `BLEND`, and double-sided materials; the main and shadow pipelines both back-face cull. The shadow pipeline currently has only a vertex stage and no base-colour texture sampling. Supporting glTF MASK correctly would require a validated cutoff and alpha-factor material path, UV and alpha texture access in both color and shadow passes, equivalent discards and depth behavior, and appropriate culling/front-face normal handling for double-sided draws. Simply enabling MASK now would create incorrect rectangular shadows. That integration was **not implemented**. The experimental leaves are closed opaque geometry and visibly cast geometry-shaped shadows, but there are no new numerical foliage shadow-hole or alpha coverage tests; do not treat this as verified cutout support. Existing tests now explicitly confirm MASK and double-sided rejection.

## Verification

| Check | Result |
|---|---|
| GCC Debug, GCC Release, Clang Debug | 31/31 each; [Debug](evidence/m7b/gcc-debug.log), [Release](evidence/m7b/gcc-release.log), [Clang](evidence/m7b/clang-debug.log). The original 30 cases remain. |
| CPU sanitizers | 18/18 selected CPU cases passed under Clang ASan/UBSan; [log](evidence/m7b/sanitizers.log). No GPU sanitizer claim. |
| Tool and asset tests | Synthetic input deterministic output, original-input protection, unsupported ICC/alpha rejection, synthetic vegetation determinism, finite geometry, normal/winding checks and production GLB importer passed. A missing external source is not silently substituted. No exhaustive seam or output-cleanup fault-injection suite. |
| Production build / SPIR-V | `BUILD_TESTING=OFF` built and all 10 SPIR-V files present in the Debug shader directory passed Vulkan 1.1 validation. |
| GPU presentation | 120 Intel and 60 llvmpipe overgrown shadow frames with synchronization validation and no reported Vulkan validation diagnostics: [Intel](evidence/m7b/intel-present.log), [llvmpipe](evidence/m7b/llvmpipe-present.log). Opaque prior GPU readback tests were retained; no new vegetation-specific numerical GPU readback was run. |
| Resize/lifecycle/order | [Native Wayland](evidence/m7b/native-lifecycle.log) and [XWayland](evidence/m7b/xwayland-lifecycle.log) resize/minimize/restore/close completed. XWayland forward/reverse screenshots after resize had no changed pixels in that view; no claim about every leaf configuration. Three uploads and three descriptor allocations/updates remained constant in that lifecycle. |
| Human motion / visual acceptance | NOT RUN for these candidates. The user's earlier stone approval did not approve close-up stone, foliage or this new scene. The sampled viewpoints are not a continuous motion test. |

## Performance and resources

Intel Iris Xe, Release, native Wayland FIFO, 1600×900, same overview camera, shadow lighting, 1024 map and 150 frames per run (30 warmup, 120 GPU timestamp samples). Each row is median / p95 milliseconds, with three interleaved runs. Period 52.0833 ns, valid bits 36. CPU timings and foliage overdraw were **not measured**; comparing the overgrown scene with the stone-only controls combines extra geometry, draws and material sampling. These results are not FPS or open-world projections.

| Scene | Run 1 | Run 2 | Run 3 | Median of medians |
|---|---:|---:|---:|---:|
| M7A diagnostic | 0.401042 / 0.527865 | 0.368698 / 0.526302 | 0.403854 / 0.524271 | 0.401042 |
| M7A soft rock | 0.406250 / 0.531562 | 0.450625 / 0.481927 | 0.369740 / 0.521510 | 0.406250 |
| Overgrown opaque geometry | 0.499219 / 0.662865 | 0.526406 / 0.573021 | 0.437344 / 0.653802 | 0.499219 |

The overgrown result is about 0.093 ms above the soft stone control by median-of-medians; this does not isolate foliage overdraw. Logs are `docs/evidence/m7b/benchmark-{old,stone,vegetation}-{1,2,3}.log`. The overgrown registry reports 15 meshes, 11,334 vertices, 17,808 stored indices and 569,928 geometry bytes; 87 draw items and 13,484 submitted triangles per pass. Three texture images and three descriptor combinations include the white fallback; two frame-slot shadow maps allocate 9,469,952 bytes on the tested Intel device. A 512×512 RGBA image with ten mip levels has 1,398,100 logical bytes and a 1024×1024 image with eleven levels has 5,592,404, excluding device allocation alignment. No separate actual texture allocation size or alpha-coverage-preserving mip test was obtained.

## Commands and next review

Run from the engine root, with the recorded local research inputs available:

```sh
python3 tools/assets/stylize_material.py research/m7b/inputs/Rock001_1K-JPG_Color.jpg assets/demo/m7b/rock-soft-512.png --assume-srgb --variant soft
python3 tools/assets/generate_m7b_vegetation.py --stone assets/demo/m7b/rock-soft-512.png --bark assets/demo/m7b/bark-soft-512.png --output assets/demo/m7b/overgrown-courtyard.glb
python3 tools/assets/generate_m7b_components.py --stone assets/demo/m7b/rock-soft-512.png --bark assets/demo/m7b/bark-soft-512.png --output-dir assets/demo/m7b
./build/debug/painter_engine --asset assets/demo/m7b/overgrown-courtyard.glb --lighting shadow --art standard --courtyard-view close
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
```

Review the actual candidates at close, middle, far and grazing views, moving continuously. Record the user's decisions using [M7B_REVIEW_TEMPLATE.md](../tasks/M7B_REVIEW_TEMPLATE.md). Further work must resolve material direction, leaf silhouette/density and temporal stability, then either implement/test restricted alpha and double-sided support or explicitly continue with opaque geometry. Do not promote CC0 derivatives to shipping assets without the separate policy decision. Windows, Android, other GPU families, dense scenes, device loss and general alpha-blended/PBR materials remain untested.

[Source manifest](evidence/m7b/source-final.sha256) SHA-256 `0ff9f0f6eee8b1ea59dd5ea3e68aade15320433cb49252618909aaca2bc439af`; [research asset manifest](evidence/m7b/generated-assets.sha256) SHA-256 `d141858f8eec3845f09c448d34b7c1490fb89e2426cd8ad5f327ac3604974d5b`. Both were verified locally. No M8 or gameplay work was started.

## Cutout continuation

The subsequent cutout work is **incomplete**. An original asymmetric RGBA fixture and fail-closed importer checks were added; MASK rendering, double-sided pipelines and transparent shadow verification are not implemented. See [M7B_MASK_REPORT.md](M7B_MASK_REPORT.md). The foliage lab has not begun.
