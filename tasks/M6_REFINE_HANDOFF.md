# PainterEngine — M6 review and next step

## M6 review: first promising architectural material
The user's arch screenshot shows weathered fragmented stone, with warm highlights against cool shadows. Preserve this appearance as the first user-approved visual direction for ancient stone structures, not formal approval of every aspect of M6. The archive source manifest matched all 86 entries. I inspected the M6 report, shader source, material presets, and matched arch evidence. I did not execute Vulkan or benchmark the engine independently.

| Element | Assessment |
|---|---|
| Ancient stone | Promising; preserve as baseline |
| Foliage | Too smooth; overly regular dots |
| Wood | Needs coherent directional grain and variation |
| Lighting | Good chromatic foundation |
| Shadows | Functional; aliased edges |
| Geometry | Primitive diagnostic shapes |
| Artistic detail | Not yet at reference-video complexity |

Much of the arch's appearance already comes from M4's baked stippled texture and M5 lighting. M6 adds further modulation, but the matched standard and painterly arch captures are very similar. This is an opportunity to move expensive artistic work offline where possible.

![User-liked arch](m6r_evidence/user-arch.png)

| Standard arch | Painterly arch |
|---|---|
| ![Standard](m6r_evidence/arch-standard.png) | ![Painterly](m6r_evidence/arch-painterly.png) |

![Same-geometry profile comparison](m6r_evidence/profiles-comparison.png)

![Standard lab](m6r_evidence/lab-mid-standard.png)
![Painterly lab](m6r_evidence/lab-mid-painterly.png)
![Sampled sweep frames](m6r_evidence/sweep-contact.png)

All images above are actual supplied engine evidence, not target concept renders. The sampled sweep does not establish continuous stability.

## Ancient stone design direction
Use the material for ruined temples, ancient gateways, city walls, pillars, bridges, staircases and old fortifications. Later M7 geometry should introduce chipped corners, irregular stone courses, actual masonry joints, and a small set of reusable modular blocks. Surface variants (dry, mossy, weathered, warm sandstone, cool granite) should share the art direction without all being the same texture. Those are future design proposals; do not build the kit in this continuation.

## Performance: actual M6 report
| Mode | Standard median (ms) | Painterly median (ms) | Ratio | Increment (ms) |
|---|---:|---:|---:|---:|
| Lit | 0.208437 | 1.331150 | 6.39x | 1.122713 |
| Shadow | 0.499740 | 1.463390 | 2.93x | 0.963650 |

Intel Iris Xe, Release, 1600x900, matched scene/camera, FIFO, 30 warmup + 120 samples, 3 runs each; median of run medians. These are GPU elapsed times in a tiny diagnostic scene, not FPS. The 2x target was advisory. Current shader performs up to eight coarse and four fine cell hashes per active fragment; plausible cost, not independently profiled. The current 27/27 GCC Debug/Release/Clang and 16/16 CPU sanitizer checks passed per report. Visual acceptance pending.

## Next step: M6 refinement (bounded)
Keep original stone asset and shader reference. Compare baked (standard shader), procedural (current painterly), and hybrid (offline generated mipmapped colour clusters plus inexpensive surface-attached variation, only if useful) under matched conditions. Prefer baked stone if its appearance is sufficient. Improve foliage and wood swatches without implementing world generation. Measure before choosing, preserve original modes and correct colour space. The hybrid is a proposed experiment, not implemented. See `M6_REFINE.md` for technical requirements, tests and report instructions.

```text
Original geometry + base material
       |
       +-- baked colour clusters --> standard lighting
       +-- current procedural ----> reference painterly lighting
       +-- baked + cheap detail ---> candidate hybrid lighting
       |
Matched captures + GPU timestamps + continuous human review
       |
Choose material backend per surface; then M7 modular stone kit
```

## Commands (current build)
No additional packages required upfront. Download and extract `PainterEngine-M6-Refine-Codex.zip` at project root.

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
sha256sum -c docs/evidence/m6/source-final.sha256
unzip -n ~/Downloads/PainterEngine-M6-Refine-Codex.zip
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
```
Expect 86 checksum matches for unchanged source and 27/27 baseline tests. Investigate mismatches/failures, don't overwrite changes blindly.

Run these individually and close each window before next:
```bash
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art standard
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art painterly --art-profile stone
./build/debug/painter_engine --scene art --lighting shadow --art painterly --art-view close
./build/debug/painter_engine --scene art --lighting shadow --art painterly --art-sweep --frames 300
```
Manual review: while moving, inspect crawling/flicker, grid seams, texture repetition, fine detail at distance and whether stone remains appealing. Record observations (including failures); approval of arch appearance alone does not verify motion. If no issues noticed, report that for the tested views, not universal absence of artifacts.

```bash
codex "$(cat tasks/M6_REFINE.md)"
```
If Codex is already running: read `tasks/M6_REFINE.md` and `tasks/M6_REFINE_HANDOFF.md`, preserve the arch, compare baked/procedural/hybrid, improve and measure bounded candidates, retain all tests, document results, do not start M7.

## After Codex
```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
cat docs/M6_REFINE_REPORT.md
```
Send final report, current source and actual comparison images. Candidate-specific launch commands will be documented by Codex; no new CLI is claimed now.

## Roadmap and limitations
M0–M5 accepted for specified Linux checks; M6 automated tests passed, visual acceptance and performance tradeoff remain open; M7 first original modular ancient stone kit follows M6 decision; M8 environment, M9 editor, M10 streaming, M11 gameplay, M12 mobile. Desktop first. Preserve all existing modes. I verified the source checksums and reviewed the supplied report and screenshots, not a local GPU run. Hybrid design, bounded refinement and kit ordering are proposed decisions. The 2x target is not a new mandatory gate. No universal anti-aliasing, performance or cross-platform claim. Windows, Android, split queues, D16, dense animated vegetation and large environments remain untested.
