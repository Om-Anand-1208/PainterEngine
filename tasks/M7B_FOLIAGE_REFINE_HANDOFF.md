# PainterEngine M7B-B refinement — complete technical handoff

## Review and decisions

Fetched branch head and comparison via GitHub; confirmed [b1aab98](https://github.com/Om-Anand-1208/PainterEngine/commit/b1aab989a7ab9f0a10e3ac22931c18e323c09b95). Inspected source, report, capture script, benchmark script, mip diagnostics, original generator and actual atlas/tree/courtyard PNGs. No independent GPU execution or engine build; tests below are the committed report's results. No remote changes. User asked for code in ZIP and reports using GPT-6.1 Terra Extra High. Preserve original-only shipping policy; current CC0 controls research only. This package proposes an experimental sprite-per-texture route, no automatic promotion or global mip policy change.

| Evidence | Finding |
|---|---|
| [Actual tree mid](https://github.com/Om-Anand-1208/PainterEngine/blob/b1aab989a7ab9f0a10e3ac22931c18e323c09b95/docs/evidence/m7b-foliage/v3-tree-mid-standard.png) | Sparse tip fans, artificial branch arrangement |
| [Tree close](https://github.com/Om-Anand-1208/PainterEngine/blob/b1aab989a7ab9f0a10e3ac22931c18e323c09b95/docs/evidence/m7b-foliage/v3-tree-close-standard.png) | Angular flat leaf silhouettes, dark bark strips |
| [Atlas](https://github.com/Om-Anand-1208/PainterEngine/blob/b1aab989a7ab9f0a10e3ac22931c18e323c09b95/docs/evidence/m7b-foliage/atlas-checker.png) | Repeated simple polygons and veins, no true dilation or antialias |
| [Courtyard](https://github.com/Om-Anand-1208/PainterEngine/blob/b1aab989a7ab9f0a10e3ac22931c18e323c09b95/docs/evidence/m7b-foliage/v3-courtyard.png) | One tree, empty environment, old rejected diagnostic camouflage |
| [Courtyard close](https://github.com/Om-Anand-1208/PainterEngine/blob/b1aab989a7ab9f0a10e3ac22931c18e323c09b95/docs/evidence/m7b-foliage/v3-courtyard-close.png) | Four parallel sparse vine stems |

Reported: GCC Debug/Release/Clang Debug 37/37; CPU ASan/UBSan 20/20 (leak detection disabled); llvmpipe subset 17/17; 12 SPIR-V modules; lifecycle checks. 546 cards, 2,916 triangles/pass, two draw items per tree, 271,536 geometry bytes. Median-of-three medians: standard MASK .296979 ms, opaque .284427, hybrid .370104, painterly .529687. Small isolated-tree diagnostic only; run variability and no overdraw/CPU/actual texture allocation evidence. The OPAQUE control is not a valid artistic substitute.

Ordinary uploaded 1024 atlas retained 218339/1048576=20.82% at level 0 and 0/64 at 8x8, all smaller levels zero; both GPUs. Implicit projected diagnostic retained 48/256 near and 0/256 strongly minified. Shadow diagnostic 16/64 caster-depth samples at each tested map size. Offline scalar threshold estimate did not change production upload. An atlas-wide correction could fill wrong cells. Independent sprites avoid cross-cell filtering at modest texture/draw cost (measure, do not promise).

## Supplied working CPU prototypes

![Original generated sprigs, checkerboard preview](m7b_refine_evidence/prototype/sprig-preview.png)

The preview is actual Python-generated imagery, not PainterEngine output or approved art. Four separate 256x256 sprites are included; use supersampled curved silhouettes, shape-aligned strokes and alpha-preserving RGB dilation as a starting point. `sprig_cards.py` aligns the texture stem point to the 3D anchor. `coverage_mips.hpp` implements power-of-two linear-light CPU mip generation, alpha-weighted RGB and scalar threshold adjustment for cutoff .5/factor1; base bytes preserved, unadjusted chain kept independent. `coverage_mips_test.cpp` and `coverage_probe.cpp` runnable in C++20 without Vulkan. See [code instructions](m7b_refine_code/README.md) and [integration outline](m7b_refine_code/VULKAN_INTEGRATION.md). Test logs and CSVs in [prototype evidence](m7b_refine_evidence/prototype/). Repeat generation yielded same hashes, GCC and Clang sanitizer CPU prototype tests and card tests passed. No actual GPU integration or validation performed here. Example sprig 0 coverage at 16x16 CPU uncorrected 48/256 and corrected 43/256, target 10910/65536=16.65%; at 2x2 uncorrected 0/4 and corrected 1/4; at 1x1 both 0/1. This is a comparison against our CPU unadjusted reduction, not a Vulkan measurement. Quantization and projection may differ.

## Next sequence

R1 original hero tree, improved sprigs, branching vine and moss, small composed courtyard with separate natural stone control. R2 opt-in actual mip-chain upload, per-image policy restriction and verification, preserve ordinary. R3 integrated screenshots, stress measurements, test matrix, human visual review. No M8. All detailed acceptance and Git instructions in [M7B_FOLIAGE_REFINE.md](M7B_FOLIAGE_REFINE.md).

## Launch from existing Linux repository

```sh
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M7B-Foliage-Refine-Codex.zip
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
codex "$(cat tasks/M7B_FOLIAGE_REFINE.md)"
```

Expected baseline 37/37 if no subsequent changes. Investigate dirty worktree/commit mismatches before editing. Existing supported v3 preview:

```sh
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v3/tree.glb --lighting shadow --art standard --foliage-view mid
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v3/courtyard.glb --lighting shadow --art standard --courtyard-view close
```

After implementation (v4 paths and flag proposed, must be documented by Codex):

```sh
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v4/tree.glb --lighting shadow --art standard --foliage-view mid --foliage-mips coverage
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
cat docs/M7B_FOLIAGE_REFINE_REPORT.md
git log -1 --oneline
git status --short
```

Review actual tree silhouette, attachment, bark, wall vine, moss, stone and motion from close/mid/far/grazing. Do not call checkpoint B complete without visual review. Prototype code requires already-installed Pillow/NumPy and C++20; no package installs needed for existing environment. Confirm actual dependency versions and output paths. If any stage is blocked, report what was actually implemented and tested, with evidence; don't add another fixture-only preparatory commit instead of production work.
