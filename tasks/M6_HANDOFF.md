# M5 accepted. We are finally moving to M6.

The completed M5 source archive, shaders, rendering architecture, acceptance report and captured shadow scene were inspected. All 78 source checksum entries matched independently. M5 is accepted for its specified Linux checks, not universal portability.

## 1. Final M5 results
| Check | Reported result |
|---|---:|
| GCC Debug | 25/25 |
| GCC Release | 25/25 |
| Clang Debug | 25/25 |
| ASan / UBSan CPU | 15/15 |
| Resource failure tests | 19/19 |
| Source integrity (independently checked) | 78/78 |

## 2. Current GPU performance
Intel Iris Xe, 1600 x 900, Debug, 30 warmup and 120 measured frames (single short comparison).
| Mode | Median GPU ms | p95 GPU ms |
|---|---:|---:|
| Legacy | 0.324219 | 0.344219 |
| Lit | 0.182656 | 0.325729 |
| Hard shadow 1024 | 0.312240 | 0.584896 |
These are GPU elapsed times for a small diagnostic scene, not FPS or an open-world forecast; run-to-run variation prevents ranking modes conclusively.

![Actual M5 shadow scene from submitted archive](m6_evidence/shadow-final.png)

![Actual M5 textured shadow arch from submitted archive](m6_evidence/arch-shadow-final.png)

# M6 — Custom painterly rendering engine
We revisited the original reference contact sheet: broken colour clusters, stippled and irregular foliage, multiscale detail, chromatic lighting. The goal is surface-attached artistic detail that responds to materials, geometry, lighting and distance, not a screen-space painting filter. The original reference assets are private inspiration, not runtime assets. M6 is a rendering experiment, not a complete visual match.

## 3. What we are building
| Checkpoint | Result |
|---|---|
| M6A | Object-local painterly mark prototype with filtering and production GPU tests |
| M6B | Distinct stone, foliage and wood profiles, neutral control, original art laboratory |
| M6C | Numerical, visual, resource, lifecycle and performance verification |

Existing `scene.vert` already exports world position; add mesh-local position. Existing `MaterialData` contains texture and factor; add separate validated style parameters and preserve default material identity. `ObjectData` is 80 bytes; a carefully laid out 48-byte addition fits the minimum 128-byte push constant budget but requires explicit stage/layout handling. A separate UBO/material path is also acceptable. Keep `tint.a` for existing diagnostics and retain the independent depth-only shadow pipeline. Preserve the established M5 light and shadow math.

## 4. Visual direction and algorithm
![Illustrative original 2D material swatches, not actual Vulkan output](m6_evidence/art-swatch-concept.png)
Stone: broken cool/warm chips. Foliage: irregular clustered green, yellow and teal marks. Wood: elongated directional marks. These are concept swatches, not engine screenshots or final assets. Start with broad patches plus fine marks, seeded in object-local coordinates; use continuous coordinate derivatives to reduce unresolved detail, and preserve linear lighting and ambient colour inside shadows. Material profiles change mark direction, scale, strength and variation. Do not use a camera/time-dependent seed or model each dot as geometry. Object translation and rotation carry marks; scaling stretches them in this initial version. Material silhouettes and dense environmental geometry are deferred.

```text
Original mesh + material + base texture
       |
       v
Object-local position -> coarse patches + fine brush marks
       |                         |
       |                  footprint filtering
       v                         v
    Base linear albedo + bounded colour variation
       |
       v
M5 directional light + ambient + shadow visibility
       |
       v
sRGB presentation (encode once)
```

Use GLSL fragment derivatives in uniform control flow and before discontinuities; procedural filtering is important for movement. References: [Khronos GLSL built-in functions](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html), [GPU Gems high-quality filtering](https://developer.nvidia.com/gpugems/gpugems/part-iv-image-processing/chapter-24-high-quality-filtering). Detailed choices in M6.md.

## 5. Run Codex
No new Linux software is required upfront. From the existing project (not a new engine):

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
sha256sum -c docs/evidence/m5b/source-final.sha256
unzip -n ~/Downloads/PainterEngine-M6-Codex.zip
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure
codex "$(cat tasks/M6.md)"
```
Expect 78 checksum matches if unchanged and 25/25 baseline tests. If changed or failing, inspect and document before proceeding. If Codex is already open: Read tasks/M6.md and tasks/M6_HANDOFF.md; implement M6A first, then M6B and M6C. Preserve old modes/tests and do not start M7. Record real results in docs/M6_REPORT.md.

## 6. Proposed commands after M6 implementation
These new flags do not exist in the uploaded M5 build. Codex must implement and document them.

```bash
./build/debug/painter_engine --scene art --lighting shadow --art standard
./build/debug/painter_engine --scene art --lighting shadow --art painterly
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb \
  --lighting shadow --art painterly --art-profile stone
```

Move close/far, around and across the scene. The marks should stay attached to the objects, different materials should be distinguishable, and the distant detail should soften rather than crawl. Compare identical views in standard/painterly modes. Report observations, not a universal no-flicker claim.

## 7. Acceptance and performance
| Required | Evidence |
|---|---|
| Neutral style matches standard; existing texture and sRGB behaviour preserved | Production GPU samples within 3 RGB bytes at named points |
| Seeded variation, material differences, local attachment | Controlled readbacks with documented invariants and tolerances |
| Fine detail fades with footprint | Controlled near/far statistics and motion captures |
| M5 lighting, ambient shadows and occlusion retained | GPU controls; unchanged prior tests |
| Invalid inputs, new resource failure paths | CPU/GPU and recovery checks |
| GCC Debug/Release, Clang Debug, CPU sanitizers, SPIR-V | Final logs; all existing 25 plus added tests |
| Intel 120 frames per named scene; llvmpipe 60 | Vulkan validation zero warnings/errors through teardown |
| Native Wayland and XWayland lifecycle | Regression logs |
| Performance | Matched standard/art lit and shadow; 30 warmup/120 samples, ideally 3 runs each; median/p95, resource accounting |

Advisory goal <=2x matched standard GPU median on the art lab, not a guaranteed threshold or a measured result. Investigate expensive algorithms rather than hide them by changing scene settings. Report CPU time separately and no FPS projection. No need to render every dot as geometry. This milestone does not require PCF, TAA, full procedural worlds or image-generation AI.

## 8. After Codex finishes
```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure
cat docs/M6_REPORT.md
```
Provide report, captures and updated source ZIP. M0–M5 accepted; M6 current; M7 procedural assets, M8 environmental rendering, M9 editor, M10 streaming, M11 gameplay, M12 mobile later. M6 should demonstrate the visual technology before building an entire environment.

## Verification and limits
The submitted archive, M5 report, relevant shader/interface source, final manifest and shadow capture were reviewed; hashes checked 78/78. M5 test and timing claims are from supplied report, not independently executed. The new ZIP is an implementation task, not engine source or compiled shader. Chosen phase structure, object-local two-scale algorithm, profiles, optional push-constant layout, CLI and advisory performance goal are proposed engineering decisions. Windows, Android, D16 fallback, split queues and other GPU families remain untested; hard-shadow aliasing/bias remain known limits. The swatches are illustrative, not the reference art or actual renderer output. M6 is not a promise to reproduce the videos with shaders alone.
