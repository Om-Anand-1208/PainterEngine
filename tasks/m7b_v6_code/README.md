# Runnable code for the V6 foliage experiment

This package contains a complete offline asset generation and independent CPU preview implementation. It also contains a complete C++ test draft for Vulkan integration (not compiled locally). Pinned source modules copied from earlier local packages match the GitHub blobs at 4219c81, see ../m7b_v6_evidence/pinned-blobs.txt. Do not replace newer repository versions with these pinned copies: use them as independently reproducible inputs and move/adapt new code to the canonical `tools/assets/` and `tests/` paths.

From engine root, no package installation:

```sh
python3 tasks/m7b_v6_code/generate_v6.py --output /tmp/painter-v6-assets
python3 tasks/m7b_v6_code/test_v6.py /tmp/painter-v6-assets --regenerate
python3 tasks/m7b_v6_code/cpu_preview.py /tmp/painter-v6-assets /tmp/painter-v6-preview --size 480
python3 tasks/m7b_v6_code/reference_eval.py --self-test
g++ -std=c++20 -O2 -I tasks/m7b_v6_code/pinned tasks/m7b_v6_code/pinned/coverage_mips_cpu.cpp -o /tmp/painter-v6-mips
/tmp/painter-v6-mips
```

- `generate_v6.py`: generates self-contained GLBs and PNGs. Two tree variants use the same growth graph, 650 cards, a shared bark candidate, and comparable geometry; v6 changes leaf sprites/placement and thick ring resolution. Courtyard uses independent seeded trees, walls, pillars, arch, path, vine and moss. No external textures. Every output protected against differing overwrite. Independent exporter includes 32-bit indices, static translations, embedded PNG, explicit clamp/repeat samplers and MASK at .5, factor 1. No production importer test was possible here; run actual importer/renderer first on your machine.
- `materials_v6.py`: fuller original branching leaf sprays, periodic strata/grain stone, bark ridges, moss mask; keep prototypes as separate assets. Bark remains stylized ridges, not geological/biological accuracy. Vines remain a simple candidate. All editable.
- `mesh_v6.py`: geometry, chain simplification, reprojection, parallel-transport sweep and GLB writer. Branch/root junctions are not welded. No claim of manifoldness.
- `cpu_preview.py`: real triangle rasterizer of exported GLBs with orthographic projection, bilinear base-level RGBA, depth testing, alpha cutoff, simple ambient/Lambert lighting; no Vulkan, no shadow maps, no mip filtering or culling. Its RGB sampling approximates rather than duplicates Vulkan sRGB filtering. The comparison is valid within its own consistent pipeline, not equivalent to a GPU capture. The darker engine output needs separate lighting review; do not change engine defaults just to reproduce this preview.
- `reference_eval.py`: evaluates aligned low-resolution binary mask sequences against high-resolution binary reference reduced to fractional coverage. It computes signed bias, full/support MAE, soft IoU, false-positive/negative area, and inter-frame residual changes. Residual change is not optical-flow corrected flicker.
- `make_reference_glb.py`, `m7b_reference_gpu.cpp`, `GPU_INTEGRATION.md`: diagnostic base-mip sampler copy, production GPU low/high harness and exact CMake integration directions. Python GLB conversion tested. GPU draft uncompiled and must be verified and adapted in local engine.
- `pinned/`: exact production C++ mip algorithm and unit test; `mip_export.cpp` runs that algorithm on arbitrary power-of-two RGBA byte files. GCC and Clang ASan/UBSan actual test logs plus eight sprite CSVs provided.

All CPU-generated artifacts, metrics, screenshots and logs in `../m7b_v6_evidence/` are included for direct review. Repeated v6 generation matched the manifest in this environment; byte identity across different versions of Pillow/NumPy is not guaranteed. If a different toolchain produces different bytes, generate into a fresh path and record hashes rather than overwrite existing evidence.
