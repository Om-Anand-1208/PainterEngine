# PainterEngine — M7B-A1 review and A2/A3 handoff

## A1 accepted for restricted scope
Reviewed feature branch `m7b-cutout-foliage` at commit [`1470fd3`](https://github.com/Om-Anand-1208/PainterEngine/commit/1470fd30ba8fe2546ecc0ea4d4b6fe2fc64befa9), changed production files, GPU test and [MASK report](https://github.com/Om-Anand-1208/PainterEngine/blob/1470fd30ba8fe2546ecc0ea4d4b6fe2fc64befa9/docs/M7B_MASK_REPORT.md) via GitHub. The branch head matched the supplied commit. A1 is production single-sided standard lit MASK, not full foliage support.

| Verification | Reported result |
|---|---|
| GCC Debug, GCC Release, Clang Debug | 33/33 each |
| CPU ASan/UBSan | 19/19 |
| Intel/llvmpipe presentation | 120/60 frames |
| Alpha 0, 127/255 | Discarded; red receiver at 0.7 |
| Alpha 128/255, 255 | Retained; white foreground at 0.3 |

Cutoff 0.5; equality survives, factor multiplication verified. Depth is winning fragment gl_FragCoord.z encoded into R32 colour, not a direct depth-image copy. Reverse order and backface culling passed in exercised cases. [Imported fixture screenshot](https://github.com/Om-Anand-1208/PainterEngine/blob/1470fd30ba8fe2546ecc0ea4d4b6fe2fc64befa9/docs/evidence/m7b-mask-a1/mask-imported.png) is available in the repo, not independently visually inspected here.

| Feature | Status |
|---|---|
| Opaque | Existing |
| Single-sided MASK standard lit | Implemented, tested |
| Cutout shadow | Pending A2 |
| Double-sided and artistic modes | Pending A3 |
| Alpha-aware mips | Pending |
| Original foliage atlas | Not started |

## A2 and A3 next
The user runs Codex with GPT-6.1 Terra Extra High. Give it one coherent assignment, with an actual A2 pass before A3; stop before foliage lab B. Do not repeat A1 implementation.

Current `Renderer.cpp` and `Pipeline.cpp` reject MASK in shadow/legacy/painterly/hybrid combinations. `shadow_scene.frag` and artistic fragments currently sample RGB only. `ShadowPass.cpp` is vertex-only, with a 128-byte two-matrix push block and no texture descriptor. `Textures.hpp` already exposes material data and texture sets. The standard main path's existing coverage payload is at offset 80, sharing the fragment region reserved for art in other modes. The art shaders use offsets 80 and 96 for two vec4s. These are reviewed source facts, not a claim that a new layout already works.

Recommended A2 architecture: reuse existing frame-local light UBO (or dedicated equivalent), leave room for model and coverage constants, bind UV texture to masked shadow shader, retain opaque path. A3: use material-dependent culling in both passes, flip backface lighting normals; one candidate is coverage at offset 112 after the existing 80+32 bytes (128 total, verify layouts). Share coverage semantics across modes. Do not extend existing shadow block to 144 bytes or require nonportable features.

```
RGBA leaf material
     |  sample alpha * material alpha factor >= cutoff
     +-------------------------+
     |                         |
Camera colour/depth       Light-space depth
hole -> receiver          hole -> light reaches receiver
leaf -> leaf depth        leaf -> caster depth -> shadow
     +-------------------------+
           Lit scene
```

The diagram is a conceptual coverage rule, not actual engine output. Camera/light sampling footprints can differ. A2 must prove shadow-depth holes directly and receiver colours numerically at 512 and 1024; A3 extends to both sides and artistic modes. See M7B_MASK_A2_A3.md for full test and lifecycle requirements. The goal is actual leaf-shaped shadows, not just transparent leaves with rectangular shadows.

## Commands (no additional packages upfront)
Run from Bash, clean working tree first. Do not overwrite local edits.

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M7B-Mask-A2-A3-Codex.zip
codex "$(cat tasks/M7B_MASK_A2_A3.md)"
```

If Codex is open: Read tasks/M7B_MASK_A2_A3.md and tasks/M7B_MASK_A2_A3_HANDOFF.md. Continue on m7b-cutout-foliage. Implement A2 production cutout shadows and verify actual shadow depth and receiver light. Only after A2 passes, implement A3 double-sided and artistic coverage. Preserve tests and opaque behaviour. Update the report, commit and push the feature branch. Stop before the foliage atlas and M8.

After Codex finishes:

```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
cat docs/M7B_MASK_REPORT.md
git log -1 --oneline
git status --short
```

Provide the new commit hash. No source ZIP upload needed. The next milestone after A2/A3 is the original foliage atlas, leaf clusters, tree and wall-mounted vine (B), with artistic and motion review separate from automated acceptance. M8 remains on hold.

## Limits and decisions
GitHub review of selected files and report, not independent GPU execution, exhaustive code audit or visual review of screenshot. Reported test results remain attributed to Codex. No remote files modified. Combining A2/A3 with a mandatory internal gate, suggested UBO and push-constant layout and deferring foliage lab are proposed engineering decisions. The package contains instructions only; no replacement source or private assets. Archive integrity verified at creation.
