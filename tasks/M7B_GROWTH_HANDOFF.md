# PainterEngine M7B — review and implementation handoff

Reviewed [60d1290](https://github.com/Om-Anand-1208/PainterEngine/commit/60d12909c1eeb9f95f13ccb270843eab8169a661) on m7b-cutout-foliage, [report](https://github.com/Om-Anand-1208/PainterEngine/blob/60d1290/docs/M7B_FOLIAGE_REFINE_REPORT.md), actual [tree](https://github.com/Om-Anand-1208/PainterEngine/blob/60d1290/docs/evidence/m7b-foliage-refine/tree-mid-standard-coverage.png), [courtyard](https://github.com/Om-Anand-1208/PainterEngine/blob/60d1290/docs/evidence/m7b-foliage-refine/courtyard-overview-standard-coverage.png), [wall close](https://github.com/Om-Anand-1208/PainterEngine/blob/60d1290/docs/evidence/m7b-foliage-refine/courtyard-close-standard-coverage.png) and [stone](https://github.com/Om-Anand-1208/PainterEngine/blob/60d1290/docs/evidence/m7b-foliage-refine/stone-new-fit-standard-ordinary.png). GitHub branch HEAD verified; no remote writes. Source and visual review only, not independently run engine. User requests code with future assignments, using GPT-6.1 Terra Extra High.

## Current truth
40/40 GCC Debug, Release, Clang Debug; 22/22 CPU ASan/UBSan (leak detection disabled), 18/18 llvmpipe subset, 24 injected texture initialization failures tested. Coverage mip helper integrated, opt-in default ordinary. GPU chain byte matches CPU on both drivers. Sprite 0 base 16.647% retained, normal quad ordinary 48/256 vs candidate 43/256; strong minification 2 vs 3/256. Shadow projected samples 12/64 at 512, 13/64 at 1024, unchanged by policy. Not general temporal acceptance. Four resize order pixels explained by equal-depth ties in controlled probe. No reason to modify depth algorithm. V4 tree 504 cards, 3316 triangles and five draws/tree/pass. Original sprigs better than polygon leaves, but repeated fan crown. Wall has sparse regular stems, moss is chunks, stone now pale but blurred/repetitive. Previous controls intact. M7B partial; no M8.

| Trees | Ordinary GPU median of medians ms | Coverage ms |
|---|---:|---:|
| 1 | .3168 | .2973 |
| 8 | .8449 | .8523 |
| 32 | 2.0967 | 2.3854 |

Small controlled scene, variable runs, not open-world performance. 32 trees submit 106112 triangles per pass, 160 draws. Coverage CPU initialization higher; CPU FIFO draw includes waits. Both policies use same Vulkan image allocation 3162128 bytes in measured isolated tree, shadow allocation 9469952 bytes.

## Code direction
Use spatial-attractor graph to distribute leaf sprigs through crown volume, not just outward/upward fans at twig tips. The included schematic shows actual generated graph/axes from seed 817, not renderer output:

![Prototype crown front and side](m7b_growth_evidence/crown-preview.png)

The graph is dense and cap-limited; adapter not production, optimize mesh generation and inspect actual GPU output. Use existing v4 mips unchanged initially; a motion path and mask comparison helper are included. See [code README](m7b_growth_code/README.md), [test log](m7b_growth_evidence/test.log). Tested three seeds for determinism, graph parent validity, monotonic positive radii and stem anchors. Paired metric test uses synthetic masks. No visual acceptance implied. Decisions: G1 crown, G2 small composed courtyard and localized material improvements, G3 real motion diagnostics; keep coverage opt-in until evidence. No new dependency.

## Commands
```sh
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M7B-Growth-Codex.zip
python3 tasks/m7b_growth_code/test_prototypes.py
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
codex "$(cat tasks/M7B_GROWTH.md)"
```
Expected current baseline 40/40. Actual existing v4 review commands:
```sh
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v4/tree.glb --lighting shadow --art standard --foliage-mips coverage --foliage-view mid
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v4/courtyard.glb --lighting shadow --art standard --foliage-mips ordinary --courtyard-view close
```
Repeat with alternate policy and move continuously. Proposed v5 paths only after Codex implements them. After task, read docs/M7B_GROWTH_REPORT.md and send commit hash and human observations. User should explicitly assess crown silhouette from multiple angles, bark continuity, stone close/far, vine attachment and moss, motion stability and shadow holes. Do not claim acceptance without this review.
