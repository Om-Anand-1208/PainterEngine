# PainterEngine: GitHub workflow and M7B continuation

Repository: https://github.com/Om-Anand-1208/PainterEngine (public); default branch main. Reviewed commit: https://github.com/Om-Anand-1208/PainterEngine/commit/a06b0a7075f2dca643c419286305ea00156c10c3. Latest reviewed commit message: M7B: add reproducible material and vegetation research. GitHub access verified for repository tree, project rules, reports and selected source files. No remote changes were made. Use the repository as the canonical source of committed changes; uncommitted local files are not visible remotely. Private references, storyline, and characters must stay outside public Git unless explicitly approved.

## Current status
M0–M5 accepted on tested Linux configurations; M6 partially visually accepted (stone direction only), M7A implemented with visual caveats, M7B research controls implemented but incomplete. Reported GCC Debug/Release and Clang Debug 31/31 each, CPU sanitizer 18/18, Intel and llvmpipe presentation. Overgrown scene median-of-medians GPU time 0.499 ms at 1600×900; no separate foliage overdraw measurement. M8 not started. These test results are reported, not independently rerun.

The [M7B report](https://github.com/Om-Anand-1208/PainterEngine/blob/a06b0a7075f2dca643c419286305ea00156c10c3/docs/M7B_REPORT.md) documents dark/repetitive stone, sparse polygonal canopy, rudimentary vines and moss, and pending continuous review. [Provenance](https://github.com/Om-Anand-1208/PainterEngine/blob/a06b0a7075f2dca643c419286305ea00156c10c3/docs/M7B_PROVENANCE.md) confirms CC0 inputs and derivatives are research-only under the original-assets-only policy.

## Next step
Prioritize restricted glTF alpha masking and double-sided foliage before another broad material revision. Material.hpp currently has texture and factor only; Glb.cpp lines 180–181 rejects MASK and double-sided; ShadowPass.cpp uses a vertex-only pipeline and backface culling; shadow.vert accepts position only and has a 128-byte push block. These were directly inspected at the pinned commit. A cutout must discard identical transparent texels in both visible and shadow passes. This enables layered leaf silhouettes instead of solid polygons/rectangular shadows. Next test one original leaf atlas, one tree and one vine. Visual approval remains separate; continue refining stone/wood later based on actual close and moving views. Scope choice is a recommendation, not completed work.

## Local commands
From existing repository root (adjust path if moved):
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git remote -v
git fetch origin
git log -1 --oneline origin/main
```
If clean and main is checked out, fast-forward only, then make a dedicated branch:
```bash
git switch main
git pull --ff-only origin main
git switch -c m7b-cutout-foliage
unzip -n ~/Downloads/PainterEngine-M7B-Mask-Codex.zip
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
codex "$(cat tasks/M7B_MASK.md)"
```
If local changes exist or branch already exists, inspect and preserve them before switching; use existing branch when appropriate. No new packages assumed. Expected baseline 31/31, unless later commits change it. After review and tests, inspect diff and staged files, commit and push feature branch as instructed; no force push. Provide commit hash and actual visual captures or links; no need to upload whole source ZIP again.

Verification limitations: no independent builds, GPU tests, full-file checksum check, or visual inspection of new GitHub captures performed in this review. Repository documentation and selected source were fetched at the exact commit. Full M7B is not accepted. No GitHub mutation was requested or performed.
