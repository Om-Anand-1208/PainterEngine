# PainterEngine — M6 refinement review and M7A handoff

## Decision
Complete a short human visual review and bounded current-path depth check, then begin M7A, the original ancient architecture kit. Do not spend another full milestone optimizing diagnostic spheres. M6 full visual acceptance remains open; stone-only development is conditional on user review and no serious renderer correctness defect. Foliage and wood are experimental and will be refined on representative geometry later.

## Independently reviewed evidence
All 93 source manifest entries in the supplied archive match. I read the refinement report and lifecycle script. I decoded the archived 960×600 forward/reverse screenshots, computed their RGB difference mask and compared it with the archived M4-R UV difference mask and historical Intel GPU CSV: 403 affected positions, 403 identical, zero new, bbox (379,170,579,281), all historical records reason=tie and delta_ulp=0. The present lifecycle script uses the original UV arch, hybrid stone profile, shadow mode. This strongly supports the old equal-depth geometry explanation, but is not a fresh GPU depth measurement. The archived 1280×720 standard and hybrid stone screenshots are pixel-identical. Current hybrid stone returns baked sample unchanged; the original stone appearance is user-approved. Do not change production depth comparison to hide fixture ties.

![M4-R original mask](m7a_evidence/m4r-uv-mask.png)
![M6 refine recomputed mask](m7a_evidence/m6r-uv-mask.png)
![Actual standard stone arch](m7a_evidence/arch-standard.png)
![Actual hybrid close lab](m7a_evidence/lab-close-hybrid.png)

## Performance and verification (reported)
Intel Iris Xe, 1600×900, Release, median of three medians, ms:

| Scene | Standard | Procedural | Hybrid |
|---|---:|---:|---:|
| Lit lab | 0.171562 | 0.977552 | 0.364531 |
| Shadow lab | 0.414062 | 1.035260 | 0.617552 |
| Shadow arch | 0.171667 | 0.306719 | 0.202448 |

Hybrid vs procedural: 62.7% lower lit, 40.3% lower shadow. Hybrid lit vs standard 2.12× (+0.192969 ms), shadow 1.49×. Advisory 2× target not met in lit but not a hard blocker for stone-only scope. Small diagnostic workloads, not open-world predictions. GCC Debug/Release and Clang Debug each 28/28; sanitizer CPU 16/16; GPU/lifecycle checks reported passed. No independent engine execution by assistant.

## Next step: M7A
Generate original stone wall, pillar, wedge-block arch, stairs, floor tile and rubble, then assemble one small ruined courtyard. Preserve approved baked stone texture and use standard mode with shadow lighting. Real chamfers/chips and gaps, consistent UV scale, modular dimensions, deterministic seeded GLB output. Avoid coplanar exterior overlap. Use current importer and renderer, no new game engine, no gameplay, foliage, world streaming or M8. Review actual assets rather than judging foliage on smooth spheres. Future M7B can tackle representative trees/wood/foliage; M8 atmosphere and environment. All new visual judgments remain pending until human review.

## Commands to execute now
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
sha256sum -c docs/evidence/m6-refine/source-final.sha256
unzip -n ~/Downloads/PainterEngine-M7A-Codex.zip
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure
```

Expected baseline: 28/28. Investigate discrepancies before proceeding. Run each interactive command separately, close the window before the next:

```bash
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art standard
./build/debug/painter_engine --scene art --lighting shadow --art hybrid --art-view close
./build/debug/painter_engine --scene art --lighting shadow --art hybrid --art-view grazing
./build/debug/painter_engine --scene art --lighting shadow --art hybrid --art-sweep --frames 300
```

Inspect the arch from near and far; move and rotate continuously; inspect foliage and wood at close, mid, far and grazing views (substitute the `--art-view` value). Write actual results into `docs/M6_VISUAL_REVIEW.md` using the supplied template. Do not mark unchecked items as passed. If sweep playback is too quick, use interactive camera movement. A foliage/wood style shortfall may remain experimental; a reproducible renderer correctness fault must be investigated before proceeding.

```bash
cp -n tasks/M6_VISUAL_REVIEW_TEMPLATE.md docs/M6_VISUAL_REVIEW.md
${EDITOR:-nano} docs/M6_VISUAL_REVIEW.md
codex "$(cat tasks/M7A.md)"
```

If nano is unavailable, use an installed editor. The task must read the recorded results before starting M7A. No new packages required upfront.

## After Codex
```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure
cat docs/M7A_REPORT.md
./build/debug/painter_engine --asset assets/demo/m7a/ruined_courtyard.glb --lighting shadow --art standard
```
Last command is prospective and assumes successful generation. Return report, source archive and actual courtyard captures.

## Limitations and decisions
No Vulkan binaries were executed by assistant; archive inspection and pixel/manifest checks only. Windows, Android, other GPUs and large environments remain unverified. M7A scope, seed-based generation, metre convention, six kit components and advisory geometry budgets are proposed engineering decisions. The package adds task files and evidence only, does not modify the engine. The old full M6 gate is explicitly not passed; new stone-only gate is an intentional narrower scope. No automatic human approval.
