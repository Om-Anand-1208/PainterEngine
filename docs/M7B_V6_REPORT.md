# M7B v6 — asset iteration and GPU coverage reference

**Status: experimental; human visual approval remains pending.** The supplied v6 candidate was executed, imported and rendered before project changes. Its fuller foliage informed a separate original-asset iteration, and the supplied GPU reference draft now runs through the existing Vulkan diagnostics. Ordinary mipmaps remain the default; coverage mips remain opt-in. M8 has not started.

## Supplied implementation and integration

At branch baseline `4219c81`, the existing Debug suite passed 43/43. The supplied generation, regeneration, mesh/winding/gutter tests, reference-evaluator self-test and pinned C++ mip test were run before changes; [test output](evidence/m7b-v6/first/supplied-tests.log). PainterEngine's `glb_probe` imported the supplied tree and courtyard (5 meshes/5 draws and 25 meshes/56 draws), then actual Vulkan frames were captured using the production importer and renderer: [first supplied tree](evidence/m7b-v6/first/v6-tree.png), [close tree](evidence/m7b-v6/first/v6-tree-close.png), [first courtyard](evidence/m7b-v6/first/v6-courtyard.png). The supplied CPU preview is independent of Vulkan: [CPU comparison](../tasks/m7b_v6_evidence/preview/tree-comparison.png).

A fresh local execution of the supplied generator was deterministic across two local runs, but its manifest bytes differed from the supplied package. The PNGs decoded to identical pixels; the GLBs had identical indices but tiny floating-point differences (maximum observed position delta 4.53e-19, normal delta 5.40e-17). Both versions are retained; see [regeneration](evidence/m7b-v6/supplied-regeneration.log) and [decoded comparison](evidence/m7b-v6/supplied-pixel-comparison.log). The supplied candidate is preserved under `assets/demo/m7b-foliage-v6-supplied/` and its original code/evidence under `tasks/m7b_v6_*`.

The integrated generator is `tools/assets/generate_m7b_v6.py`, with `m7b_v6_geometry.py` and `m7b_v6_materials.py`. It reuses the project's existing growth, card and architecture modules. Seed 817 produces original leaf, bark, stone and moss textures without external images; prior assets and CC0 controls remain separate. Run `python3 tools/assets/generate_m7b_v6.py --output assets/demo/m7b-foliage-v6` to reproduce in the tested environment; different existing bytes are protected from overwrite. [Generated asset manifest](../assets/demo/m7b-foliage-v6/manifest.json) and [source hashes](evidence/m7b-v6/source-sha256.txt) identify the inputs and outputs. Python 3.15.2, Pillow 12.3.0 and NumPy 2.5.5 were used; cross-version byte identity is not guaranteed.

The final tree retains 650 attached cards and spatial growth, with a 0.02952 m maximum anchor reprojection displacement. Nineteen major tapered collars and longer root transitions were added, the original bark fissure pattern and foliage scale/orientation were adjusted, wall UV variation and additional branching ivy and wall moss were added, and existing path/ground elements retained. Collars penetrate their parent surfaces and are **not welded**; roots, some joins and repeated leaf cards remain visible. The mesh tests verify finite values, triangle winding, bounded anchor displacement, positive collar count and absence of exact duplicate trunk triangles. They do not prove manifoldness or exclude all coplanar/intersecting surfaces. The final tree submits 6,320 triangles per pass versus the actual v5 tree's 5,676; the courtyard has 57 draw items, 27 meshes and 18,548 submitted triangles per pass. The supplied unmodified v6 tree had 5,732 triangles and is preserved separately.

## Actual matched Vulkan views

V5 and v6 tree captures below use actual repository v5 and final v6 GLBs, identical fixed camera, standard shadow lighting, ordinary mips, and 1280×720 XWayland capture. Geometry and material appearance differ by design. Both remain pending human review.

| View | Actual v5 | Final v6 |
|---|---|---|
| Close / branch junction | [v5](evidence/m7b-v6/v5-tree-close.png) | [v6](evidence/m7b-v6/v6-tree-close.png) |
| Mid | [v5](evidence/m7b-v6/v5-tree-mid.png) | [v6](evidence/m7b-v6/v6-tree-mid.png) |
| Far | [v5](evidence/m7b-v6/v5-tree-far.png) | [v6](evidence/m7b-v6/v6-tree-far.png) |
| Grazing | [v5](evidence/m7b-v6/v5-tree-grazing.png) | [v6](evidence/m7b-v6/v6-tree-grazing.png) |
| Front / side / back | [front](evidence/m7b-v6/v5-tree-front.png), [side](evidence/m7b-v6/v5-tree-side.png), [back](evidence/m7b-v6/v5-tree-back.png) | [front](evidence/m7b-v6/v6-tree-front.png), [side](evidence/m7b-v6/v6-tree-side.png), [back](evidence/m7b-v6/v6-tree-back.png) |
| Courtyard eye / overview | [eye](evidence/m7b-v6/v5-courtyard-eye.png), [overview](evidence/m7b-v6/v5-courtyard-overview.png) | [eye](evidence/m7b-v6/v6-courtyard-eye.png), [overview](evidence/m7b-v6/v6-courtyard-overview.png) |

The same wall geometry, camera and lighting compare [historical stone](evidence/m7b-v6/historical.png), [CC0 raw research control](evidence/m7b-v6/cc0-raw-control.png), [v5 original](evidence/m7b-v6/v5-stone.png), and [v6 original](evidence/m7b-v6/v6-stone.png). CC0 is research-only and not an input to the v6 candidate. The [hybrid](evidence/m7b-v6/v6-tree-mid-hybrid.png) and [painterly](evidence/m7b-v6/v6-tree-mid-painterly.png) comparisons use the existing global stone profile and are diagnostic, not a material-specific artistic recommendation. `python3 tests/m7b_v6_capture.py` reproduces captures in the same graphical environment.

A separate actual GPU depth/discard comparison used the same 24 camera poses and ordinary mip policy at 320×180. Winning foliage pixels had a median of 827 for actual v5 and 2,491 for final v6; per-pose relative gains ranged from +98.7% to +414.3% in this sample. [Per-pose counts](evidence/m7b-v6/v5-v6-coverage-24.csv). This is screen coverage in specific views, not a claim that more foliage is aesthetically preferable or that all conditions have improved.

## Supersampled GPU reference

The adapted `tests/m7b_v6_reference_gpu.cpp` renders the same tree, camera, alpha discard, culling and depth behavior at 320×180 for ordinary and coverage policies and at 1280×720 for a base-level-linear reference. The latter is reduced to fractional coverage over 4×4 subpixels. `m7b_v6_reference_verify` checks that the production importer sees identical decoded base images, mesh vertices/indices, materials, transforms, tint and wrap modes in original and diagnostic-reference GLBs; only GLB sampler filtering is changed. The engine's default white sampler remains unchanged. A separate numerical explicit-LOD test confirmed on [Intel](evidence/m7b-v6/sampler-intel.log) and [llvmpipe](evidence/m7b-v6/sampler-llvmpipe.log) that linear non-mip sampling selects the base where the mipmapped control selects an averaged level. [Identity check](evidence/m7b-v6/reference-identity.log). The first identity test incorrectly required the engine's built-in white sampler to change; that test failure is retained in [the initial log](evidence/m7b-v6/reference-identity-initial.log), and the corrected check distinguishes it from GLB samplers.

Two poses ran on both drivers, then 24 and 240 poses on Intel. A binary winning-foliage mask is formed from production diagnostic depth output for full tree, foliage-only and solid-only draws; it uses actual fragment discard and excludes opaque depth ties, not a beauty-image threshold. Frame zero was rendered repeatedly for a static stability check. Empty mask and invalid-dimension evaluator cases are separately tested. The 240-pose 4× reference is finite supersampling, not exact ground truth or proof of flicker-free rendering.

| Metric, 240 Intel poses | Ordinary | Coverage |
|---|---:|---:|
| Median full-image MAE | 0.006761 | 0.006446 |
| Median MAE over support | 0.139319 | 0.131883 |
| Median soft IoU | 0.843030 | 0.851752 |
| Median relative area bias | −4.50% | −2.88% |
| Median false-positive area, pixels | 143.75 | 153.38 |
| Median false-negative area, pixels | 245.75 | 220.28 |
| Median adjacent residual-change MAE | 0.006724 | 0.006580 |

In this tested path coverage mode had lower full-image and support MAE in 240/240 poses; ordinary had the smaller absolute area bias in one pose. Coverage also had a larger median false-positive area. Adjacent residual change includes real camera motion and is not optical-flow-corrected flicker. [Summary](evidence/m7b-v6/reference-240-summary.json), [per-frame metrics](evidence/m7b-v6/reference-240-per-frame.csv), and selected [ordinary](evidence/m7b-v6/reference-ordinary-120.png), [coverage](evidence/m7b-v6/reference-coverage-120.png), and [fractional reference](evidence/m7b-v6/reference-fraction-120.png) masks are preserved. The default was not changed.

Four additional poses compared 4× and 8× base-sampled references (1280×720 versus 2560×1440). Full-image fractional MAE between references ranged 0.000815–0.003448, and support MAE 0.0149–0.0279; [convergence output](evidence/m7b-v6/convergence.log). Four actual low/high lit-color comparisons on fractional foliage edges had linear-RGB mean errors 0.01173–0.01539 for ordinary and 0.01088–0.01445 for coverage. [Edge color results](evidence/m7b-v6/color-edge.json). These differences include silhouette aliasing and lighting as well as possible color fringing; they do not establish absence of halos.

## Light-space reference and receiver illumination

A separate diagnostic copies actual shadow-depth images for the v6 foliage at 512 and 1024, for two light directions and both policies. A base-level-linear 2048 shadow map with the same light projection supplies a finite fractional reference: 4× per axis for 512 and 2× for 1024. It uses the same actual leaf geometry and masked shadow pipeline; occupancy is derived from copied depth, not inferred from receiver color. [Intel metrics](evidence/m7b-v6/shadow-metrics-intel.json), [llvmpipe metrics](evidence/m7b-v6/shadow-metrics-llvmpipe.json), and [automated Intel run](evidence/m7b-v6/shadow-final-intel.log). The following Intel values show why area alone is insufficient:

| Shadow map / light | Ordinary area bias | Coverage area bias | Ordinary full MAE | Coverage full MAE |
|---|---:|---:|---:|---:|
| 512 / A | +124.75 | +118.75 | 0.006863 | 0.006827 |
| 512 / B | +128.88 | +56.88 | 0.006065 | 0.006064 |
| 1024 / A | +317.00 | +59.00 | 0.004368 | 0.004395 |
| 1024 / B | +303.50 | +11.50 | 0.003825 | 0.003853 |

In the two 1024 tests, coverage reduced aggregate area bias while slightly increasing full-image MAE. This does not establish which policy is universally preferable. A separate receiver test compares lit and shadowed RGB only on depth-visible ground pixels. On Intel at 512/light A, 988/7,161 receiver pixels were darkened by foliage with ordinary mips and 989 with coverage; receiver-only controls had zero darkened pixels. Two map sizes, two lights, foliage-only and full-tree cases were run on [Intel](evidence/m7b-v6/receiver-intel.log) and [llvmpipe](evidence/m7b-v6/receiver-llvmpipe.log). These counts use a 12-byte summed-RGB threshold and are not a supersampled receiver-illumination oracle. Existing controlled tests retain alpha cutoff equality, factor, opaque and distinct-depth order checks; broader hardware, moving light paths and human inspection remain open.

Reproduce the camera and light-space references from the source root, with a graphical session:

```sh
cmake --build build/debug
./build/debug/m7b_v6_reference_verify assets/demo/m7b-foliage-v6/v6-tree.glb build/debug/v6-base-reference.glb
VK_LAYER_VALIDATE_SYNC=1 ./build/debug/m7b_v6_reference_low assets/demo/m7b-foliage-v6/v6-tree.glb /tmp/v6-reference 240
VK_LAYER_VALIDATE_SYNC=1 ./build/debug/m7b_v6_reference_high build/debug/v6-base-reference.glb /tmp/v6-reference 240
python3 tests/m7b_v6_reference_eval.py /tmp/v6-reference/ordinary /tmp/v6-reference/coverage /tmp/v6-reference/reference /tmp/v6-reference/metrics
VK_LAYER_VALIDATE_SYNC=1 python3 tests/m7b_v6_shadow_pair.py build/debug/m7b_v6_shadow_reference_gpu assets/demo/m7b-foliage-v6/v6-tree.glb build/debug/v6-base-reference.glb /tmp/v6-shadow
```

The 8× executable is `build/debug/m7b_v6_reference_8x`. Run it and the 4× executable with the same four-pose count into separate temporary directories, then run `python3 tests/m7b_v6_convergence.py /tmp/v6-4x/reference /tmp/v6-8x/reference` to repeat the convergence comparison. The camera reference's optional `--color` argument produces actual lit-color readbacks for `tests/m7b_v6_color_eval.py`; it has no shadows and its edge-color metric is not a pure fringe detector. Temporary full-resolution PGM/PPM frames are not committed.

## Performance and density

Intel Iris Xe, Release, native Wayland FIFO, fixed far camera and placements, 1600×900, standard shadow lighting, ordinary mips; three interleaved runs per case, each with 30 warmup and 120 GPU timestamp samples. V5 is the real prior GLB, not the supplied reconstructed control. Values are GPU median / p95 milliseconds:

| Trees | V5 run 1 | V5 run 2 | V5 run 3 | V6 run 1 | V6 run 2 | V6 run 3 |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0.1895 / 0.2563 | 0.2452 / 0.2845 | 0.2208 / 0.2437 | 0.2395 / 0.3303 | 0.2780 / 0.3506 | 0.3289 / 0.3637 |
| 8 | 0.5520 / 0.6051 | 0.4139 / 0.6373 | 0.3598 / 0.5430 | 0.5507 / 0.6898 | 0.5672 / 0.6842 | 0.6156 / 0.8023 |
| 32 | 1.5637 / 1.6293 | 1.9098 / 2.0803 | 1.7498 / 2.1748 | 2.2716 / 2.3697 | 2.2876 / 2.6110 | 2.0193 / 2.1193 |

Both groups use 5 unique meshes and submit 5/40/160 draw items per pass. V5 submits 5,676/45,408/181,632 triangles; v6 submits 6,320/50,560/202,240. Packed mesh buffers are 392,348 versus 410,460 bytes; the measured tree's actual Vulkan image allocations are 3,162,128 bytes for both, plus 9,469,952 bytes of shadow maps. Four 256² RGBA mip chains use 1,398,096 logical bytes. Renderer initialization ranged 8.17–20.70 ms for v5 and 8.49–23.09 ms for v6 across runs. Median CPU draw-call wall times were approximately 16.64–16.66 ms including FIFO waits. These are variable small-scene timings with different foliage densities, not an open-world performance estimate. [Benchmark script](../tests/m7b_v6_benchmark.py) and `evidence/m7b-v6/bench-*.log` record exact runs.

A separate 320×180 proxy sums viewport-clipped projected card triangle area and divides by foliage-only surviving depth/discard pixels; it includes transparent card area and overlap, excludes trunk occlusion and is not a hardware counter. No near-plane triangles were skipped. [Full log](evidence/m7b-v6/overdraw-proxy.log).

| Trees | V5 area / pixels / ratio | V6 area / pixels / ratio |
|---:|---:|---:|
| 1 | 6,349 / 108 / 58.79 | 8,982 / 723 / 12.42 |
| 8 | 38,561 / 485 / 79.51 | 53,314 / 3,710 / 14.37 |
| 32 | 253,014 / 5,676 / 44.58 | 355,605 / 12,579 / 28.27 |

The v6 views cover more pixels, so these costs and ratios do not isolate a speedup or quality gain at equal visual density.

## Lifecycle, depth order and current limits

The first host-XWayland minimize/restore harness failed to observe resumption twice with v6, and the unchanged v5 control failed similarly; those logs are retained. An X11 state probe showed minimize reached `WM_STATE=3` and a later restore reached `WM_STATE=1`, with presentation resuming. After changing the harness to wait for the engine's suspension event before restoring and using an ICCCM map request, the host-XWayland resize/minimize/restore/close test completed in forward and reverse order. This supports a harness-timing explanation but does not prove the cause of every earlier failure. An isolated nested-XWayland attempt separately failed to create the test window and remains unresolved. [Host lifecycle](evidence/m7b-v6/lifecycle.log), [state probe](evidence/m7b-v6/x11-state.log), [failed nested attempt](evidence/m7b-v6/nested-xwayland.log). Native Wayland's headless compositor lifecycle completed: [log](evidence/m7b-v6/native-lifecycle.log).

Five 960×600 reverse-order pixels differed in the host lifecycle capture, at (436,248), (554,283), (576,328), (573,337), and (639,353); the same positions differed with shadows disabled. A per-item production-pipeline probe found two exactly equal encoded fragment depths at each of those positions: [investigation](evidence/m7b-v6/depth-investigation.log). This explains those observed ties, not all possible cases. The production LESS comparison was not changed.

Remaining work includes welded/manifold branch junctions, richer natural materials and composition, more varied foliage, broader color/fringe and moving-shadow analysis, physical input retesting and Windows/Android/other GPU validation. The eye-level result is still a small test scene, not an approved final artwork. Human visual approval is pending; use [the prior review checklist](../tasks/M7B_FOLIAGE_REVIEW.md) for an interactive assessment.

## Regression and review status

- GCC Debug, GCC Release and Clang Debug each passed **50/50** tests, retaining the previous 43 and adding v6 asset regeneration/import, decoded-reference identity, sampler, color-edge, receiver, camera-reference and shadow-reference checks. Logs: [Debug](evidence/m7b-v6/debug-tests.log), [Release](evidence/m7b-v6/release-tests.log), [Clang](evidence/m7b-v6/clang-tests.log). Clang used `-C Debug`.
- The llvmpipe Vulkan/presentation subset passed **25/25**: [log](evidence/m7b-v6/llvmpipe-tests.log). CPU ASan/UBSan passed **25/25** with leak detection disabled: [log](evidence/m7b-v6/sanitize-tests.log). The [BUILD_TESTING=OFF build](evidence/m7b-v6/no-tests-build.log) and [12 available Vulkan 1.1 SPIR-V validations](evidence/m7b-v6/spirv.log) passed. Vulkan synchronization validation was enabled for the reported GPU runs. No system packages were installed.
- The 240-pose mask run was made before adding the optional color-output flag to the diagnostic; that flag does not change its mask path. Four-pose color and 4×/8× convergence runs were performed with the later diagnostic. The final source and the [asset manifest](../assets/demo/m7b-foliage-v6/manifest.json) are identified in [source-sha256.txt](evidence/m7b-v6/source-sha256.txt).
- For lifecycle reproduction, build the X11 helper with `cc tests/m7b_v6_window.c -o build/qa/window-v6 -lX11` and run `python3 tests/m7b_v6_lifecycle.py`; its event wait is part of the test. The separate nested-XWayland window-creation failure remains unresolved despite the successful host-XWayland and native Wayland runs.
- Production renderer and registered-test behavior were unchanged after the full regression run; standalone lifecycle and convergence tools were finalized afterward and exercised separately. Human visual approval, a complete moving-shadow reference, general coplanar/manifold verification, physical controls and broader OS/GPU testing remain open. The user has not approved this appearance.
