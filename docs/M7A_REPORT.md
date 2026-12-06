# M7A stone courtyard

**Status:** the bounded stone-only M6 gate passed, and an experimental original stone kit and courtyard have been generated and tested. The new courtyard has not been approved visually by the user. Full M6 visual acceptance, foliage and wood remain pending; M7B, M8 and gameplay have not started.

## M6 bounded closeout

The user approved the existing ancient stone direction and reported inspecting the arch continuously at near and far distances without noticing flicker, crawling, popping or attachment problems. The exact mode and duration were not supplied. This is recorded as user-reported evidence in [M6_VISUAL_REVIEW.md](M6_VISUAL_REVIEW.md), not an automated visual judgment. The 93-entry M6 refinement source manifest verified before changes and the Debug baseline passed 28/28. The approved original stone GLB and PNG still match their prior hashes.

The [current production-path comparison](evidence/m7a-gate/mask-comparison.log) found exactly 403 affected pixels, identical to the archived refinement mask, the earlier M4-R mask and all 403 historical Intel GPU CSV coordinates; each historical row reports an equal-depth tie. In a fresh [GPU arch test](evidence/m7a-gate/current-gpu-arch.log), the UV arch had 403 ties and no non-ties; the separated-depth control had zero changed pixels. The original depth algorithm was not changed. This supports the historical fixture explanation for the tested path, not a claim about every scene.

## Original asset kit

Generate with Python 3.15.2 and the standard library:

```sh
python3 tools/assets/generate_m7a.py --seed 714
# Alternative seed: choose a separate empty output directory.
python3 tools/assets/generate_m7a.py --seed 715 --output /tmp/painter-m7a-715
```

The generator refuses to overwrite a file with different bytes. Same inputs and the tested Python version reproduce byte-identical GLBs; cross-version floating-point byte identity has not been established. The seed controls the rubble dimensions. The PNG in every asset is byte-identical to `assets/demo/m4/arch_stipple.png`, SHA-256 `7b64ca047c4a54a7b57e8d8c2540ff28eb5a6d93b5414d1c472a9732be7666d3`; see [embedded texture checks](evidence/m7a/embedded-texture.log). No reference-video material or external image was used. Dimensions below are approximate metres; triangles are per module.

| Original module | Width × height × depth | Triangles | Geometry |
|---|---|---:|---|
| wall | 3.964 × 2.17 × 0.60 | 448 | 4×4 separated chamfered blocks |
| pillar | 0.76 × 2.80 × 0.76 | 84 | chamfered base, shaft and capital |
| arch | 3.46 × 3.715 × 0.64 | 188 | two supports, 11 radial wedge blocks with angular gaps |
| stairs | 2.40 × 1.10 × 2.085 | 140 | five individually supported chamfered steps |
| floor tile | 1.88 × 0.12 × 1.88 | 28 | chamfered tile on a 1.92 grid |
| rubble | 1.053 × 0.337 × 1.14 | 84 | three seed-sized chamfered fragments |

The scene uses nine unique meshes: the six types plus three alternate UV-offset copies of the floor tile. Four offsets reduce identical adjacent stamps while sharing geometry across nodes; regular repetition and a visible grid remain. UV projection is based on local metres, the existing repeat sampler and the original mipmapped sRGB texture. There are no new texture variants. Adjacent voussoirs have a 0.024-radian angular separation and tiles have 0.04 m gaps. Steps extend to the ground. The entrance and wall row were moved clear of the floor after a GPU-confirmed contact tie. Some bottom faces lie at the floor plane and hidden internal faces are retained; there is no exhaustive computational proof of non-intersection for every hidden or possible future placement. Geometry is intentionally simple and angular rather than a finished chipped masonry set.

The asset test verifies reproducible bytes, valid GLB structure and loading through the production importer, texture bytes, repeat/mipmap sampler, indexed bounds, finite data, unit normals, winding, wedge and tile gaps, node reuse and selected placement checks. Generated output hashes are in [source-final.sha256](evidence/m7a/source-final.sha256); the courtyard SHA-256 is `19aa583820c3a0c93128da7278bfa0c511d8ad472a7110650d7311783b3f13b6`.

## Courtyard and actual images

The roughly 20.2 m wide scene has 64 floor pieces, four wall segments, an entrance arch, four pillars, stairs and five rubble groups: 79 draw items, 4,668 submitted triangles per pass. The geometry is reused per node, with ordinary per-item draw calls; this is not hardware instancing. The standard renderer and existing shadow lighting are used. The camera can move freely through the scene; there is no collision or gameplay.

Actual Intel XWayland images at 1280×720: [overview](evidence/m7a/overview.png), [close](evidence/m7a/close.png), [grazing](evidence/m7a/grazing.png), and [reverse-order overview](evidence/m7a/overview-reverse.png). These are engine captures, not visual approval. The kit is noticeably regular, walls are repetitive and the small courtyard has no surrounding environment; shadow edges remain hard. The captured views cannot prove quality from all angles.

## Tests and depth investigation

| Check | Actual result |
|---|---|
| Final GCC Debug / GCC Release / Clang Debug | 30/30 each; logs [Debug](evidence/m7a/gcc-debug.log), [Release](evidence/m7a/gcc-release.log), [Clang](evidence/m7a/clang-debug.log). The expanded texture/sampler assertions were rerun separately and passed on all configurations. |
| Clang ASan/UBSan CPU | 17/17, [log](evidence/m7a/sanitizers.log); no GPU sanitizer claim. |
| Production build and shaders | `BUILD_TESTING=OFF` built. The 10 SPIR-V files present in the Debug shader directory passed `spirv-val --target-env vulkan1.1`. |
| Intel / llvmpipe | 120 Intel and 60 llvmpipe courtyard shadow frames, synchronization validation enabled, no Vulkan validation diagnostics: [Intel](evidence/m7a/intel-present.log), [llvmpipe](evidence/m7a/llvmpipe-present.log). |
| Fixed-camera forward/reverse | Actual 1280×720 overview screenshots differ at zero pixels. Production-pipeline 960×600 GPU colour/depth control yields zero changed pixels on Intel and [llvmpipe](evidence/m7a/llvmpipe-gpu-order.log); the test fails if any changed pixel remains. |
| Native Wayland / XWayland | Resize, minimize, restore and close completed: [native](evidence/m7a/native-lifecycle.log), [XWayland](evidence/m7a/xwayland-lifecycle.log). Forward/reverse XWayland captures after resizing have no changed pixels. Texture lifetime stayed at 2 uploads, 2 allocations and 2 updates. Native headless compositor logged unrelated desktop-service warnings. |

The first courtyard had one repeatable changed pixel after XWayland resize. Fresh per-object GPU readback identified `floor-4-0` and `entrance` at `(575,282)` with equal depth `0.993236959`, zero ULP difference: [CSV](evidence/m7a/overlap-depth.csv), [log](evidence/m7a/overlap-gpu-order.log). The same difference occurred in lit mode, so it was not isolated to shadow sampling. Moving the entrance and wall row to leave a 0.02 m gap before the floor eliminated the observed tie. This is evidence for those cameras and devices, not proof that no other geometry can ever produce an equal-depth pixel.

Useful commands:

```sh
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
python3 tests/m7a_capture.py
./build/debug/painter_engine --asset assets/demo/m7a/ruined_courtyard.glb --lighting shadow --art standard --courtyard-view overview
```

`--courtyard-view close` and `grazing` select the other documented starting views; omit the option for the importer-fit camera. Interactive camera movement is existing engine functionality, without collision. Actual physical user testing of movement in this new scene has not been reported.

## Performance and resources

Intel Iris Xe, Release, Wayland FIFO, 1600×900, fixed overview, standard shading and 1024 shadow map. Each run uses 150 frames, discards 30 warmup and measures 120 GPU timestamp samples; period 52.0833 ns and 36 valid timestamp bits. No other test workload was intentionally run during the three runs. CPU timing is not implemented. These numbers are GPU elapsed times in this small scene, not FPS or a prediction for an open world.

| Run | Median ms | p95 ms |
|---|---:|---:|
| 1 | 0.271667 | 0.325260 |
| 2 | 0.264271 | 0.340312 |
| 3 | 0.272135 | 0.314948 |

Median of the three medians is **0.271667 ms**. Raw [run 1](evidence/m7a/benchmark-1.log), [run 2](evidence/m7a/benchmark-2.log), [run 3](evidence/m7a/benchmark-3.log). The main and shadow passes each submit 79 item draws (158 combined when shadows are enabled). The registry reports 9 meshes, 1,848 vertices, 3,168 stored indices and 93,984 geometry bytes; repeated instances submit 4,668 triangles per pass. Two texture images and two texture descriptor combinations include the default fallback; no per-frame uploads or allocations were observed in lifecycle counters. The 128×128 RGBA stone has eight mip levels and 87,380 logical bytes, excluding allocation alignment; the actual separate texture allocation was not measured. Two 1024 shadow images used 9,469,952 allocation bytes on this Intel device.

## Limitations and provenance

Full M6 visual acceptance, foliage, wood, and human visual approval of the new courtyard remain pending. Fixed views, two GPUs and the tested drivers do not establish quality or correctness for all devices, views, dense scenes, Windows, Android, split queues or D16 fallback. The generated asset budget is advisory, not a streaming or open-world guarantee. There is no gameplay, collision, editor, terrain, tree generator or new lighting model. No system packages were installed.

The final source/asset manifest is [source-final.sha256](evidence/m7a/source-final.sha256), SHA-256 `2dcdcfe59626eb0423adc011972eb71460ac4c76ef4547e86a98c0312282000b`; it verified successfully. The pre-M7A refinement snapshot is `../PainterEngine-M6Refine-Experimental.zip`. Existing historical evidence and original assets remain present. M7B and M8 have not begun.
