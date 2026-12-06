# PainterEngine — M7B MASK A1 handoff

## Review and decision
Reviewed feature branch [m7b-cutout-foliage](https://github.com/Om-Anand-1208/PainterEngine/tree/m7b-cutout-foliage), [7967978](https://github.com/Om-Anand-1208/PainterEngine/commit/796797898c076c4889a4fee55f28ab94a291bf1c), [continuation report](https://github.com/Om-Anand-1208/PainterEngine/blob/796797898c076c4889a4fee55f28ab94a291bf1c/docs/M7B_MASK_REPORT.md), and selected production files. At review the branch was one commit ahead of main and zero behind. The change is fixture/tests/documentation only. No production MASK, double-sided or cutout-shadow support exists. The reported GCC Debug/Release and Clang Debug results were each 32/32, CPU sanitizers 19/19. These results do not verify MASK rendering: the new tests intentionally verify rejection. Do not repeat fixture generation; implement the feature.

| File | Work |
|---|---|
| `src/scene/Material.hpp` | Alpha mode/cutoff and material identity |
| `src/scene/Glb.cpp` | Restricted MASK import, validation |
| `shaders/scene.frag` | Alpha sampling, discard before colour/depth writes |
| `src/render/Pipeline.cpp` / `Renderer.cpp` | Production binding, validation and explicit mode gating |
| `src/render/ShadowPass.cpp` | Later A2: texture-aware shadow caster; presently vertex-only, two mat4 push constants occupy 128 bytes |
| `tests/mask_fixture_checks.py` | Evolve MASK rejection to positive checks, retain unsupported cases |

## Sequence

```
A1: single-sided production lit/standard color + depth cutout
  -> A2: texture-aware cutout shadow pass
  -> A3: double-sided and all artistic modes
  -> B: original leaf atlas, tree and vine laboratory
```

Only A1 is assigned now. A2/A3/B remain pending. This is a deliberately narrower experimental gate, not a relaxation of the final M7B requirements. Other modes must reject MASK explicitly until implemented and verified; OPAQUE behavior stays unchanged. The existing 4x4 texture includes 0,127,128,255 alpha; at cutoff .5 with unit factor, the first two discard and the latter two survive. A discarded fragment must leave the receiver's color AND depth intact. Distinct-depth controls avoid the historical coplanar arch ties.

## Commands
No additional packages required upfront. From the existing local repository, inspect status before switching; if there are uncommitted changes, preserve them and resolve before proceeding. Do not reset or force-push.

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M7B-Mask-A1-Codex.zip
codex "$(cat tasks/M7B_MASK_A1.md)"
```

If Codex is already running: Read tasks/M7B_MASK_A1.md and tasks/M7B_MASK_A1_HANDOFF.md. Continue on the existing feature branch. Implement A1 through actual production rendering before adding more preparatory fixtures. Verify colour AND depth on Intel and llvmpipe; keep unsupported modes explicitly rejected. Stop before A2/B/M8. Update reports, commit and push the feature branch only.

After Codex finishes:

```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
cat docs/M7B_MASK_REPORT.md
git status --short
git log -1 --oneline
```

Send the pushed commit hash and report status; no source ZIP required. Actual A1 screenshot and GPU readback evidence should be committed where appropriate, with private references excluded. The original M7B research assets remain research-only.

## Review limitations
GitHub source/report and branch comparison were inspected, but the engine, tests and GPU were not independently executed. No remote files were changed by this review. The A1/A2/A3 split, narrow supported mode and requirement to reject other MASK combinations until verified are proposed engineering decisions. A1 is not complete until actual production cutout and numeric colour/depth tests pass. The final M7B visual gate remains open.
