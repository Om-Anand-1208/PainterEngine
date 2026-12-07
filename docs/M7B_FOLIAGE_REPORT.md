> Historical checkpoint B report: the subsequent [foliage refinement](M7B_FOLIAGE_REFINE_REPORT.md) adds an opt-in experimental GPU upload path and v4 assets; its acceptance remains open.

# M7B checkpoint B — foliage experiment

**Status: INCOMPLETE; visual acceptance pending.** These are experimental original assets. The tree and wall vine render, but the courtyard is sparse, the foliage is visibly angular and dark, and the historic stone has not been replaced. No person has approved this foliage, vine, bark, moss or scene. No M8 work was started.

## Assets and provenance

`tools/assets/generate_m7b_foliage.py` generates all plant images and geometry locally with Python's seeded PRNG (seed 817) and Pillow; it does not fetch or use CC0 images or private references. The courtyard reuses the existing original M7A architecture generator and historic M4 stone texture; the historic stone is a diagnostic control, not a close-up approval. `python3 tools/assets/generate_m7b_foliage.py` writes `assets/demo/m7b-foliage-v3/` and refuses to overwrite different bytes. Pillow 12.3.0 was already installed; no packages were installed. The earlier first and v2 outputs and captures are preserved. See [v3 manifest](evidence/m7b-foliage/generator-v3.log) for SHA-256 of all six assets.

The 1024² RGBA atlas has sixteen 256² cells: rows 0–1 broad leaves, row 2 narrow leaves, row 3 small groups. It uses muted green, teal and yellow-green tones, procedurally drawn silhouettes and veins, transparent leaf-coloured RGB backgrounds and 12-pixel UV insets. It does **not** implement actual edge dilation, complex brush marks, antialiased silhouettes, or verified mip-level isolation between neighboring cells. Bark is an original 512² directional stripe candidate. Material alpha factor is 1, cutoff 0.5, double-sided MASK. The original GLBs embed their images. The tree has 546 two-triangle cards in one leaf mesh, joined to branch skeletons, and one bark mesh; the vine has 40 cards and one stem mesh. The wall vine was repositioned after the first capture showed it hanging above the wall and its leaves edge-on. Both branches and leaf attachments need closer visual inspection, and the sparse four parallel vine stems need more natural growth. No new moss was generated.

## Actual rendered comparisons

All tree comparisons use Intel Iris Xe, XWayland, 1280×720, the same imported geometry, camera, shadow light and 1024 shadow map. Artistic profiles use the current CLI defaults rather than per-material assignments. The opaque version uses identical geometry and texture, so its opaque rectangles are a diagnostic, not an art proposal.

| View | Standard | Hybrid | Painterly |
|---|---|---|---|
| Close | [standard](evidence/m7b-foliage/v3-tree-close-standard.png) | [hybrid](evidence/m7b-foliage/v3-tree-close-hybrid.png) | [painterly](evidence/m7b-foliage/v3-tree-close-painterly.png) |
| Mid | [standard](evidence/m7b-foliage/v3-tree-mid-standard.png) | [hybrid](evidence/m7b-foliage/v3-tree-mid-hybrid.png) | [painterly](evidence/m7b-foliage/v3-tree-mid-painterly.png) |
| Far | [standard](evidence/m7b-foliage/v3-tree-far-standard.png) | [hybrid](evidence/m7b-foliage/v3-tree-far-hybrid.png) | [painterly](evidence/m7b-foliage/v3-tree-far-painterly.png) |
| Grazing | [standard](evidence/m7b-foliage/v3-tree-grazing-standard.png) | [hybrid](evidence/m7b-foliage/v3-tree-grazing-hybrid.png) | [painterly](evidence/m7b-foliage/v3-tree-grazing-painterly.png) |

[Atlas on checkerboard](evidence/m7b-foliage/atlas-checker.png); [same geometry opaque mid](evidence/m7b-foliage/v3-tree-mid-opaque.png); [first tree iteration](evidence/m7b-foliage/first/tree.png); [revised courtyard overview](evidence/m7b-foliage/v3-courtyard.png); [vine on wall](evidence/m7b-foliage/v3-courtyard-close.png); [courtyard hybrid](evidence/m7b-foliage/v3-courtyard-hybrid.png), [painterly](evidence/m7b-foliage/v3-courtyard-painterly.png). Screenshots are actual engine frames, not reference imagery. Captures were made with `python3 tests/m7b_foliage_capture.py`. Close foliage is visibly angular and crown coverage remains limited; a denser crown was tested after the first tree capture. The grove, convincing bark and natural foliage direction remain incomplete. Continuous-motion review, dedicated vine close-up, prior opaque vegetation comparison with matched camera, and human evaluation are not complete.

## Alpha coverage experiment

A new diagnostic imports the real tree through the production importer, uploads its atlas using the ordinary `Textures` code, copies every actual Vulkan mip level back to the CPU, checks the base image byte-for-byte and counts alpha bytes >= 128 (the 0.5 threshold). Both [Intel](evidence/m7b-foliage/atlas-mips-intel-final.log) and [llvmpipe](evidence/m7b-foliage/atlas-mips-llvmpipe-final.log) were run with synchronization validation. Results are **whole-atlas texel fractions**, not projected fragment coverage or shadow receiver coverage. The atlas is identical across v2 and v3.

| Level / dimensions | Intel retained / total | llvmpipe retained / total |
|---|---:|---:|
| 0 / 1024² | 218339 / 1048576 | 218339 / 1048576 |
| 1 / 512² | 55223 / 262144 | 55223 / 262144 |
| 2 / 256² | 13741 / 65536 | 13741 / 65536 |
| 3 / 128² | 3402 / 16384 | 3402 / 16384 |
| 4 / 64² | 835 / 4096 | 836 / 4096 |
| 5 / 32² | 223 / 1024 | 223 / 1024 |
| 6 / 16² | 48 / 256 | 48 / 256 |
| 7 / 8² | 0 / 64 | 0 / 64 |
| 8 / 4² | 0 / 16 | 0 / 16 |
| 9 / 2² | 0 / 4 | 0 / 4 |
| 10 / 1² | 0 / 1 | 0 / 1 |

A bounded CPU *evaluation* searches a single threshold/alpha scalar per level using the readback histogram, targeting the level-0 whole-atlas fraction 0.20822430. [Intel candidate CSV](evidence/m7b-foliage/coverage-candidate-intel.csv) and [llvmpipe CSV](evidence/m7b-foliage/coverage-candidate-llvmpipe.csv) record the ordinary fraction, best attainable fraction and scalar. For example Intel level 6 changes 48/256 to a calculated 53/256, and level 7 changes 0/64 to 16/64; level 10 cannot represent the reference. Ties and discrete texel counts limit precision; a global fraction can also damage individual cells. The experiment does not upload adjusted mips, alter glTF cutoff semantics, or modify the default texture pipeline. It does not establish linear-light adjusted color, actual GPU sampling of the adjusted candidate, temporal stability, or isolated sprig coverage. Coverage-preserving mip acceptance remains open. Earlier asymmetric MASK regression remains in the suite; its previously recorded implicit-LOD result was 127/256 base versus 256/256 minified.

The same diagnostic copies the actual atlas into a controlled production-pipeline MASK quad and samples a 16×16 color target using implicit LOD. Both drivers retain 48/256 samples at the normal quad footprint and 0/256 at strong UV minification. At shadow sizes 512 and 1024, 16/64 regularly spaced projected shadow-depth samples retained the caster depth and the rest saw the receiver depth, on both drivers. These samples use the whole atlas on a diagnostic quad; they are not counts for the actual tree canopy, a moving view, individual sprigs, or all shadow texels. The color and shadow sample footprints and denominators differ. The asymmetric fixture supplies separate factor, backface, depth and receiver-illumination checks; it does not prove the adjusted atlas candidate.

Reproduce readback and evaluation:

```sh
VK_LAYER_VALIDATE_SYNC=1 ./build/debug/foliage_mips_gpu assets/demo/m7b-foliage-v3/tree.glb build/debug/foliage-mips
python3 tools/assets/evaluate_foliage_mips.py build/debug/foliage-mips
```

## Regression, performance and open work

Intel Iris Xe, Release, native Wayland FIFO, 1600×900, fixed mid tree camera, shadow lighting and 1024 shadow map; three interleaved runs per mode, each with 30 warmup and 120 GPU timestamp samples. The opaque case uses the identical tree and atlas with only alpha mode changed; it draws opaque rectangles. Values are median / p95 milliseconds per run:

| Mode | Run 1 | Run 2 | Run 3 |
|---|---:|---:|---:|
| Standard MASK | 0.296979 / 0.363437 | 0.280469 / 0.329948 | 0.340781 / 0.393854 |
| Standard OPAQUE | 0.284427 / 0.347031 | 0.281562 / 0.331823 | 0.295990 / 0.342552 |
| Hybrid MASK | 0.394010 / 0.436875 | 0.370104 / 0.407552 | 0.265000 / 0.343594 |
| Painterly MASK | 0.406406 / 0.462760 | 0.625781 / 0.660104 | 0.529687 / 0.643125 |

These are small isolated-tree GPU timings, not CPU time or open-world predictions. Variation is substantial. The tree contains 2 scene instances and 2 unique meshes (2 draws per pass), 5,376 vertices and 8,748 indices = 2,916 submitted triangles per pass, including 1,092 leaf triangles. Packed mesh buffers total 271,536 bytes. Logs report 3 images, 3 texture combinations, 1 sampler and shadow allocations of 9,469,952 bytes; actual texture allocation bytes were not instrumented. Logical full RGBA mip chains for the 1024² atlas and 512² bark are 5,592,404 and 1,398,100 bytes respectively, excluding image alignment and other textures. Overdraw, separate CPU timings and a repeated-tree stress case were not measured. Reproduce with `python3 tests/m7b_foliage_benchmark.py`.

### Validation and known gaps

- The starting GCC Debug suite passed 35/35. The added tests check deterministic regenerated bytes against shipped v3, finite/nondegenerate mesh indices, card winding and same-cell UVs, alpha gutters, production GLB import, and actual GPU atlas mips. These do not prove attachment, full-mesh winding, or absence of mip cross-cell bleed.
- Final GCC Debug, GCC Release and Clang Debug suites each passed 37/37 with native Wayland and synchronization validation enabled: [Debug](evidence/m7b-foliage/final-debug.log), [Release](evidence/m7b-foliage/final-release.log), [Clang](evidence/m7b-foliage/final-clang.log). The Clang multi-config runner initially omitted `-C Debug`, so those tests were not run; the linked final log is the corrected rerun. [llvmpipe Vulkan/presentation subset](evidence/m7b-foliage/final-llvmpipe.log) passed 17/17.
- [ASan/UBSan CPU suite](evidence/m7b-foliage/sanitize.log): 20/20 with leak detection disabled. [BUILD_TESTING=OFF build](evidence/m7b-foliage/no-tests-build.log) passed. All 12 available debug SPIR-V modules passed [`spirv-val --target-env vulkan1.1`](evidence/m7b-foliage/spirv-val.log).
- Intel XWayland ran four resizes, minimize, restore and close for normal and reversed courtyard draw order, with synchronization validation enabled and no validation messages; the resulting 960×600 images were identical in this case. See [lifecycle log](evidence/m7b-foliage/lifecycle.log). This does not change or disprove the known equal-depth ties in other scenes. [Headless native Wayland compositor lifecycle](evidence/m7b-foliage/native-lifecycle.log) also completed on this asset. Earlier user-confirmed physical input checks remain recorded in the M4-R documents; this task did not repeat physical input testing.
- Resource teardown and failure injection remain covered by existing tests; this change did not introduce a renderer allocation or new texture upload policy. Windows, Android, other GPUs, independent full production-atlas front/back/factor/cutoff/receiver validation, minified shadow movement, fringing and cross-cell bleed remain unverified. No broad cross-platform or flicker-free claim is made.
- **Open artistic work:** refine the atlas with asymmetric irregular leaves, true structure-aligned broken color, proper RGB dilation, and sprigs; improve branch hierarchy, canopy density, bark, wall vine and moss; produce a convincingly overgrown courtyard. A separate user review must assess the actual assets using [review template](../tasks/M7B_FOLIAGE_REVIEW.md). No human visual acceptance is implied by the rendered screenshots.
- **Open technical work:** test a real opt-in foliage mip chain in both GPU passes against relevant cell and projected coverage, neighboring-cell bleed and moving views; measure overdraw, dense-tree stress, CPU time and texture allocation costs. The current scalar calculation is an offline experiment, not a production solution.

[Source checksums](evidence/m7b-foliage/source-sha256.txt); [asset manifest](evidence/m7b-foliage/generator-v3.log). The scoped checkpoint remains incomplete until the unresolved work is addressed and reviewed.
