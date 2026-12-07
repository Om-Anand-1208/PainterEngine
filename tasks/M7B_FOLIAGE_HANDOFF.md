# PainterEngine — M7B foliage laboratory handoff

Reviewed 2026-12-07. Feature branch `m7b-cutout-foliage`, commit [b18f3f7](https://github.com/Om-Anand-1208/PainterEngine/commit/b18f3f7ec48e64ff8747c6b7a1cd1129ab88d057). GitHub is source of truth. User runs GPT-6.1 Terra Extra High in Codex. M7B checkpoint A is accepted for the specified Linux controlled tests; the next stage is B, not M8. No remote changes made by this review.

## Verification and findings

| Check | Reported result |
|---|---|
| GCC Debug / Release / Clang Debug | 35/35 each |
| CPU ASan/UBSan | 19/19 |
| Controlled rendering configurations | 7/7 |
| Shadow resource failure points | 25 |
| Cutout shadow depth | holes 0.5, retained texels 0.3 |
| Draw-order differences | 8 Intel pixels explained by equal encoded depth ties; no production depth change |
| Alpha coverage during minification | base 127/256, minified 256/256; ordinary mipmaps do not preserve coverage |

Actual pinned [MASK report](https://github.com/Om-Anand-1208/PainterEngine/blob/b18f3f7ec48e64ff8747c6b7a1cd1129ab88d057/docs/M7B_MASK_REPORT.md). Actual diagnostic captures reviewed through GitHub, not aesthetic acceptance:

![Imported cutout diagnostic](../docs/evidence/m7b-mask-a3/imported-mask-shadow.png)

![Receiver readback diagnostic](../docs/evidence/m7b-mask-a2/shadow-readback.png)

Images are in the existing repository, not duplicated in this ZIP; pinned links: [imported capture](https://github.com/Om-Anand-1208/PainterEngine/blob/b18f3f7ec48e64ff8747c6b7a1cd1129ab88d057/docs/evidence/m7b-mask-a3/imported-mask-shadow.png), [shadow readback](https://github.com/Om-Anand-1208/PainterEngine/blob/b18f3f7ec48e64ff8747c6b7a1cd1129ab88d057/docs/evidence/m7b-mask-a2/shadow-readback.png).

| Intel small diagnostic arch, 1600x900 Release | Median of medians |
|---|---:|
| Opaque | 0.378490 ms |
| Masked | 0.415104 ms |
| Difference | +0.036614 ms (+9.7%) |

Substantial run variability. Not a dense vegetation or open-world benchmark. No separate overdraw measurement yet.

## Why foliage mips need attention

`src/render/Textures.cpp` uses ordinary linear Vulkan blits for mips. `tests/mask_a3_gpu.cpp` measures the coverage change; camera and shadow sample footprints may differ. Averaging alpha and applying a binary cutoff can drastically change coverage.

![Coverage schematic](m7b_b_evidence/coverage-concept.svg)

A bounded foliage-specific mip experiment is appropriate, with ordinary behavior preserved for unrelated textures. Exact coverage at very coarse mip levels may be impossible. Atlas gutters and edge-dilated RGB matter as much as cutoff scaling. B1 visible assets should not be blocked by universal mip research.

## Asset direction and checkpoints

| B1 | B2 | B3 |
|---|---|---|
| Original atlas, hero tree, attached vines, representative bark and courtyard | Evaluate coverage-aware mips on actual foliage and compare against ordinary | Integrate, capture, test, benchmark, deliver human review |

Visual progression (schematic, not engine output):

```
leaf silhouette + venation + colour clusters -> RGBA atlas
branch skeleton + roots + twigs -> oriented leaf clusters
atlas + branch meshes -> original tree / wall vine GLB
GLB -> standard / hybrid / painterly + cutout shadows
isolated assets -> overgrown courtyard -> user visual review
```

Art target: detailed natural leaf silhouettes that read as fragmented green, yellow and teal brush clusters at mid range, recognizable leaves close up, irregular but coherent canopy lobes, visible branches and gaps. Vines follow architecture and attach naturally, wood grain follows growth, moss belongs in crevices, stone must not resemble army camouflage. Avoid repeated smooth balls, sparse diamonds, random dots and massive intersecting cards. No dependence on external assets for original atlas. Use CC0 materials only as clearly labeled controls; no private reference videos/frames or storyline in public Git. Keep the current original-assets-only release policy.

The current `generate_m7b_vegetation.py` builds seven-sided trunk/branch tubes, thick opaque diamond leaves, and box moss; retain it as a comparison, not a final artistic design. The MASK implementation now gives the asset generator a better option. Use actual geometry plus textured leaf clusters rather than assuming a shader alone will make a convincing tree. Prefer baked appearance + standard lighting initially; compare hybrid/painterly with identical framing.

## Commands now

No additional packages required upfront. In Bash, from the existing clone (verify path if moved):

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M7B-Foliage-Codex.zip
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
codex "$(cat tasks/M7B_FOLIAGE.md)"
```

Stop if dirty worktree or baseline failure; inspect before proceeding, don't discard local work. Expect at least the current 35/35 baseline if HEAD unchanged. Codex should read this handoff and the task/review files, implement B1 then B2/B3 and stop before M8. Use actual tested CLI commands; proposed assets `assets/demo/m7b-foliage/tree.glb`, `vine.glb`, `courtyard.glb` are not current files. After implementation the intended courtyard launch is:

```bash
./build/debug/painter_engine --asset assets/demo/m7b-foliage/courtyard.glb --lighting shadow --art standard
./build/debug/painter_engine --asset assets/demo/m7b-foliage/courtyard.glb --lighting shadow --art hybrid --art-profile foliage
```

The second command applies the profile globally if current CLI behavior is retained; use only as a diagnostic, not a material-correct production recommendation. Codex should document appropriate material assignments and commands. For an isolated tree, use the same flags on tree.glb. The generator and asset filenames are proposed conventions, not verified current outputs.

After Codex:

```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
cat docs/M7B_FOLIAGE_REPORT.md
git log -1 --oneline
git status --short
```

Inspect actual tree/vine/courtyard interactively with the review template. Provide commit hash and visual observations. Codex should commit and push branch, not merge main.

## Limitations and decisions

GitHub branch HEAD, commit comparison, report, selected source and tests and actual diagnostic PNGs were inspected. I did not independently build or run Vulkan/sanitizers, validate every file checksum or measure GPU timings. Prior report has historical unsupported-MASK sections and README has conflicting M7B wording; update them without erasing history. Windows, Android, other GPU families, split queues, alpha BLEND, non-unit vertex alpha, exact coarse mip coverage and artistic approval remain outside the verified scope. B1-before-generic-mip-work, a scoped candidate in B2, 1K atlas, original tree and vine, bounded moss/wood work, and continuing the current branch without merging are proposed engineering decisions. M8 is on hold. Full technical requirements in `M7B_FOLIAGE.md`.
