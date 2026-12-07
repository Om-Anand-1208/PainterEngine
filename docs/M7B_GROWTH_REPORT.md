> Historical growth report: the subsequent [v6 report](M7B_V6_REPORT.md) records fuller foliage and fractional GPU-reference results. Visual approval remains pending.

# M7B spatial growth and moving-view validation

**Status: experimental; visual review and several validation steps remain open.** V5 replaces the radial fan tree with a spatially grown crown and places independently seeded trees around an arch, path and small courtyard. It is not human-approved. The canopy remains thin in some views, branches and roots have visible joins, the ground and architecture remain simple, and vine and moss placement need further artistic work. M8 has not started.

## Prototype and v5 assets

Before integration, `test_prototypes.py`, `crown_growth.py`, and `motion_probe.py path` were run. [Actual prototype results](evidence/m7b-growth/prototype/actual-run.log), [generated graph](evidence/m7b-growth/prototype/crown.json), and [front/side schematic](evidence/m7b-growth/prototype/crown-preview.png) are preserved. Seed 817 produced 540 nodes and 650 cards with 122 unconsumed attractors; the graph had 207 tips, 157 branch points and 176 single-child nodes. This is a cap-limited growth heuristic, not a biological simulation or an approved image. The supplied per-edge capped-tube adapter was inspected before integration and not used as production geometry. It was subsequently run against the actual repository modules: its trunk alone generated 12,936 triangles; see [adapter output](evidence/m7b-growth/prototype/adapter-run.log).

`python3 tools/assets/generate_m7b_growth.py` produces original v5 assets in `assets/demo/m7b-foliage-v5/`, refusing to overwrite different bytes. It uses the spatial-attractor graph and four independent sprigs: two v4 sprites and two newly drawn branching shapes. Three tree structures use independent seeds 817, 821 and 941. The generator simplifies each chain of single-child graph nodes with a 0.04 m geometric tolerance, builds continuous ring sweeps with root-distance-based longitudinal UVs, and projects every leaf anchor onto its retained chain. For seed 817, 539 original edges become 511 swept segments in 364 chains; the largest measured anchor displacement was 0.02952 m. Joins between chains are not welded and remain visible in close views; root flare tubes retain their older construction. The hero has 650 attached cards and **5,676 triangles per pass**, above the advisory v4 budget of 3,316.

The first v5 candidate and its [actual tree](evidence/m7b-growth/v5-first-tree-mid.png) are preserved in `assets/demo/m7b-foliage-v5-first/`. After inspecting it, the second candidate used larger cards, bounded attachment displacement and a different longitudinal bark pattern. The courtyard was then adjusted with a raised stepping-stone path and moss/rubble near the walls and tree bases; [the preceding eye-level view](evidence/m7b-growth/iteration2/v5-courtyard-eye.png) is preserved. An early first-capture script requested a nonexistent `stone-new.glb` from the first-v5 folder after the tree/courtyard captures; the script was corrected and the final matched captures succeeded. That earlier failed log is retained as evidence, not a test pass.

The courtyard contains a recognizable arch, two wall sections, three seed-varied trees, branching wall vine, shallow textured moss cards and stone rubble. The original v5 stone uses fine noise, thin directional mineral marks and small fissures; it does not use the separate CC0 research control. The result remains sparse and the stone is relatively flat. V4 and all earlier assets are intact. Output hashes and measured graph statistics are in [generation.log](evidence/m7b-growth/generation.log); Python, Pillow and NumPy are offline authoring dependencies already installed in the environment.

## Matched production captures

The following were captured with the same camera, geometry-specific assets, shadow light, ordinary mip policy and 1280×720 XWayland window. V4 and v5 geometry necessarily differs; comparisons do not isolate geometry costs or match leaf coverage. Standard rendering was used without a global stone art profile on the trees.

| View | V4 | V5 |
|---|---|---|
| Tree close / bark | [v4](evidence/m7b-growth/v4-tree-close.png) | [v5](evidence/m7b-growth/v5-tree-close.png) |
| Tree mid | [v4](evidence/m7b-growth/v4-tree-mid.png) | [v5](evidence/m7b-growth/v5-tree-mid.png) |
| Tree far | [v4](evidence/m7b-growth/v4-tree-far.png) | [v5](evidence/m7b-growth/v5-tree-far.png) |
| Tree grazing | [v4](evidence/m7b-growth/v4-tree-grazing.png) | [v5](evidence/m7b-growth/v5-tree-grazing.png) |
| Courtyard overview | [v4](evidence/m7b-growth/v4-courtyard-overview.png) | [v5](evidence/m7b-growth/v5-courtyard-overview.png) |
| Courtyard eye level | [v4](evidence/m7b-growth/v4-courtyard-eye.png) | [v5](evidence/m7b-growth/v5-courtyard-eye.png) |
| Same wall and camera, stone | [v4](evidence/m7b-growth/v5-stone-v4-fit.png) | [v5](evidence/m7b-growth/v5-stone-v5-fit.png) |

The [CC0 raw-stone research control](evidence/m7b-foliage-refine/stone-raw-control-fit-standard-ordinary.png) is historical research, not a shipped v5 texture. Use `python3 tests/m7b_growth_capture.py v4 v5` to reproduce the fixed captures. The `--courtyard-view eye` camera is at 1.7 m; free-flight controls remain available. No human motion or visual acceptance is implied.

## Actual moving-view and shadow measurements

The existing opt-in `--foliage-mips coverage` implementation, ordinary default and cutoff behavior were not modified. A bounded GPU test implements the exact mathematical pose sequence from `motion_probe.py poses(240)` (camera calculations are ultimately represented as floats), rendering the actual v5 tree at 320×180 with the production standard pipeline. For each pose and policy it reads back the full-scene, leaves-only and trunk-only diagnostic fragment-depth outputs. The binary mask marks depth-winning foliage and excludes an equal-depth opaque trunk that was submitted first. This uses actual alpha discard and depth tests, not a brightness threshold of a beauty image. The same initial pose rendered twice yielded identical depth readbacks for both policies. The test also records real lit/shadowed color frames; the compact GIFs are palette-converted readbacks, not source art.

- [Ordinary 240-frame clip](evidence/m7b-growth/ordinary-motion.gif), [coverage clip](evidence/m7b-growth/coverage-motion.gif), and [paired metrics CSV](evidence/m7b-growth/paired-masks.csv). Selected binary masks and contact sheets are in the same evidence directory.
- Across 240 frames, ordinary winning-foliage coverage ranged 160–5,108 pixels out of 57,600; coverage mode ranged 255–5,573. Coverage retained 89–536 more pixels per paired frame in this path. Paired mask IoU ranged 0.5866–0.8837, median 0.7463. This quantifies the difference between policies, not correctness or improvement against ground truth.
- Adjacent-frame changes include camera movement and parallax; they are not a direct measurement of flicker. No independently supersampled reference, complete view-phase sweep, or human continuous-motion review has been completed.
- With actual v5 foliage in the shadow pass, 8×8 sampled shadow-depth positions retained foliage at 512 resolution: ordinary/coverage 5/64 for light A and 6/64 for moved light B; at 1024: ordinary 6/64 and 5/64, coverage 7/64 and 5/64. These are sparse light-space samples, not whole-map coverage. [Intel GPU output](evidence/m7b-growth/motion-intel.log).

To reproduce the actual 240-frame sequence and compute the supplied paired metrics:

```sh
VK_LAYER_VALIDATE_SYNC=1 ./build/debug/m7b_growth_motion_gpu assets/demo/m7b-foliage-v5/tree.glb /tmp/painter-growth-motion 240
python3 tests/m7b_growth_motion_export.py /tmp/painter-growth-motion docs/evidence/m7b-growth
python3 tasks/m7b_growth_code/motion_probe.py compare /tmp/painter-growth-motion/ordinary/mask-png /tmp/painter-growth-motion/coverage/mask-png /tmp/painter-growth-paired.csv
```

A separate controlled receiver test renders the actual v5 foliage with a ground receiver, compares lit and shadowed color only at pixels where the receiver wins the depth test, and uses a threshold of 12 in summed RGB bytes to count darkening. It also draws the receiver without foliage as a control. At 512 shadow resolution on Intel, 473/7,161 visible receiver pixels were darkened with ordinary mips and 526/7,161 with coverage for light A; for moved light B the counts were 593 and 653. At 1024 they were 541/560 and 690/714 respectively. Receiver-only controls had zero darkened pixels. These are color-difference counts in one diagnostic configuration, not a claim of ground-truth shadow accuracy. [Intel](evidence/m7b-growth/receiver-intel.log) and [llvmpipe](evidence/m7b-growth/receiver-llvmpipe.log) have separate numerical results.

## Performance and foliage-area proxy

Intel Iris Xe, Release, native Wayland FIFO, 1600×900, 1024 shadow map, standard rendering and ordinary mipmaps; the fixed far camera and placements are the same for v4 and v5. Three runs are interleaved; each has 30 warmup and 120 GPU timestamp samples. GPU median / p95 milliseconds for each run:

| Trees | V4 run 1 | V4 run 2 | V4 run 3 | V5 run 1 | V5 run 2 | V5 run 3 |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0.3563 / 0.3893 | 0.3698 / 0.4016 | 0.3282 / 0.3941 | 0.2507 / 0.3557 | 0.3055 / 0.3477 | 0.3183 / 0.3764 |
| 8 | 0.5662 / 0.7916 | 0.9191 / 0.9535 | 0.7653 / 0.8331 | 0.5501 / 0.5855 | 0.5713 / 0.6095 | 0.5765 / 0.6293 |
| 32 | 2.2680 / 2.5707 | 2.3245 / 2.4155 | 2.1037 / 2.4213 | 1.7453 / 2.2990 | 1.7397 / 2.1800 | 1.7063 / 1.7910 |

Each group shares five unique meshes and submits 5/40/160 draws per pass. V4 submits 3,316/26,528/106,112 triangles per pass; v5 submits 5,676/45,408/181,632. V4 uses 301,416 bytes of packed mesh buffers versus 392,348 for v5. Both tested trees report 3,162,128 bytes of Vulkan image allocations and 9,469,952 bytes of shadow allocation; four 256² RGBA sprite chains use 1,398,096 logical bytes. Renderer initialization across runs ranged 10.1–17.3 ms for v4 and 7.8–16.8 ms for v5. Median CPU draw-call wall times were approximately 16.65–16.67 ms, including FIFO presentation waits, not isolated CPU processing. The performance run used the existing release renderer before the later addition of the eye-view CLI selector; that selector does not alter the fixed far camera or renderer path. Logs: `evidence/m7b-growth/bench-*.log`; reproduce with `python3 tests/m7b_growth_benchmark.py`.

The following **proxy**, measured at 320×180 from the same far camera, sums clipped projected areas of all card triangles and divides by pixels surviving a foliage-only production depth/discard pass. It counts transparent card area and overlap, does not account for occlusion by trunks, is not a hardware overdraw counter, and reports no skipped near-plane triangles. [Measurement log](evidence/m7b-growth/overdraw-proxy.log).

| Trees | V4 projected area / surviving pixels / ratio | V5 projected area / surviving pixels / ratio |
|---:|---:|---:|
| 1 | 21,558 / 606 / 35.57 | 6,349 / 108 / 58.79 |
| 8 | 122,514 / 2,367 / 51.76 | 38,561 / 485 / 79.51 |
| 32 | 872,299 / 8,593 / 101.51 | 253,014 / 5,676 / 44.58 |

The v5 foliage is substantially less screen-filling in these views. Its lower measured GPU time despite more submitted triangles therefore does not establish an efficiency win at equal visual density, nor does it predict open-world performance.

## Window lifecycle and depth order

The actual v5 courtyard completed four resizes, minimize, restore and close on Intel XWayland with coverage mips and validation enabled; native Wayland headless compositor lifecycle also completed. One pixel, (554,359), differed when the courtyard submission order was reversed. It changed at the same location with shadows disabled. A per-item production-pipeline depth probe found two surviving items with identical encoded depth 0.993080616 at that point; [depth investigation](evidence/m7b-growth/depth-investigation.log). This explains the observed tie in the tested setup, not every possible draw-order case. The existing LESS comparison was not changed. User-confirmed physical input history remains in earlier reports; this task did not repeat physical input tests.

## Regression results and remaining limits

- GCC Debug, GCC Release and Clang Debug each passed **43/43 tests**, retaining the previous 40 and adding deterministic growth assets, moving-view GPU masks and receiver-shadow checks. Logs: [Debug](evidence/m7b-growth/debug-tests.log), [Release](evidence/m7b-growth/release-tests.log), [Clang](evidence/m7b-growth/clang-tests.log). Clang used multi-config `-C Debug`.
- The llvmpipe Vulkan/presentation subset passed **20/20**; the new motion regression uses four poses there, while the full 240-pose capture was performed on Intel. [llvmpipe log](evidence/m7b-growth/llvmpipe-tests.log). CPU ASan/UBSan passed **23/23** with leak detection disabled: [sanitizer log](evidence/m7b-growth/sanitize-tests.log). The deterministic/import asset check was also run separately against the final courtyard.
- [`BUILD_TESTING=OFF` build](evidence/m7b-growth/no-tests-build.log) and [12 available Vulkan 1.1 SPIR-V validations](evidence/m7b-growth/spirv.log) passed. The tested Vulkan paths ran with synchronization validation enabled. Existing coverage-policy failure injection remains in the preserved regression suite.
- [Source/input checksums](evidence/m7b-growth/source-sha256.txt) and the [asset manifest](evidence/m7b-growth/generation.log) record the generated outputs. The toolchain used Python 3.15.2, Pillow 12.3.0 and NumPy 2.5.5; byte identity across other versions is not established. No system packages were installed.
- Remaining work includes a supersampled coverage reference, detailed phase/fringe testing, human continuous-motion review, branch-junction welding, denser and more varied crown design, richer masonry/vines/moss and broader platform/GPU testing. The masks and receiver tests cover specific configurations and do not establish general temporal or shadow correctness. No Windows or Android validation was performed.

For interactive review, launch the tree and courtyard using the commands in the README, move continuously at close, mid, far and grazing distances, and compare ordinary and coverage mips before recording observations. The v5 appearance has not been approved.
