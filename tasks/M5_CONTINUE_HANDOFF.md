# M5 continuation: finish lighting, then implement shadows

We do not need another recovery milestone. M5 is partially implemented and M5A acceptance remains open. M5B has not started. Review of the latest source archive, shaders, renderer, mesh registry, tests and report confirmed that all 63 source manifest entries match (manifest SHA-256 `9444b0b8a3728b1f78e881cfb29ce093b200ee95d2a4e9c56c3861b4bfebd627`). This is integrity verification, not independent GPU execution.

## 1. Current progress

| Check | Reported result |
|---|---|
| GCC Debug | 20/20 |
| GCC Release | 20/20 |
| Clang Debug | 20/20 |
| ASan/UBSan CPU | 13/13 |

M0–M4 accepted; M5A directional/ambient lighting and valid normal transforms implemented; invalid geometry handling pending; M5B shadow mapping not started; performance pending; M6 on hold.

## 2. Actual M5A problem

`shaders/scene.vert` unconditionally computes `transpose(inverse(mat3(object.model))) * normal`. Scaling by `(2,0,3)` makes the matrix singular; GLSL inverse is undefined for singular or poorly conditioned inputs. See [GLSL built-in functions](https://docs.vulkan.org/glsl/latest/chapters/builtinfunctions.html).

![Conceptual singular transform](m5_continue_evidence/singular-transform.svg)

| File | Finding |
|---|---|
| Glb.cpp | Imported zero normals and singular transforms rejected |
| MeshRegistry.cpp | Finite normals checked; zero normals can pass |
| Renderer.cpp | No explicit singular model preflight before recording |
| scene.vert | Unconditional inverse |
| scene.frag | Lit guard for some invalid normals; legacy directly normalizes |
| lighting_gpu.cpp | Valid cases tested, invalid cases absent |

Prefer rejecting invalid programmatic geometry at CPU boundaries before GPU submission and safe shader handling of degenerate interpolation. Validate draw input before image acquisition and test rejection/recovery in production path. A fragment guard cannot undo an undefined vertex inverse.

## 3. Two-stage continuation

| M5A closeout | M5B shadows |
|---|---|
| Validate singular/ill-conditioned transforms and zero vertex normals | Light-space depth pass |
| Test rejection and subsequent valid draw through real path | Sampled depth map per frame slot |
| Safe interpolated normal handling and numerical GPU readback | Hard shadow visibility, ambient remains |
| Verify earlier lit cases and mark gate | Independent shadow readback, resource/lifecycle tests and timings |

Use existing M5.md as full contract. No M6 until all mandatory M5 items pass. PCF optional. See [Vulkan synchronization examples](https://docs.vulkan.org/guide/latest/synchronization_examples.html). Keep Vulkan 1.1.

## 4. Existing visual evidence

These are original captures from the supplied archive, before the final normal-guard refinement, not shadow or final acceptance evidence.

![Legacy mode](m5_continue_evidence/legacy.png)
![Lit mode](m5_continue_evidence/lit.png)
![Lit textured arch](m5_continue_evidence/arch-lit.png)

## 5. Package

`tasks/M5_CONTINUE.md`, `tasks/M5_CONTINUE_HANDOFF.md` and `tasks/m5_continue_evidence/`. The package adds tasks only, does not overwrite engine code. Continue existing M5 specification and report template, no additional packages needed upfront.

## 6. Commands

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
sha256sum -c docs/evidence/m5/source-current.sha256
unzip -n "$HOME/Downloads/PainterEngine-M5-Continue-Codex.zip"
cmake --build build/debug
set -o pipefail
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure 2>&1 | tee /tmp/painter-m5-continue-baseline.log
codex "$(cat tasks/M5_CONTINUE.md)"
```

Expect 20/20 baseline tests; investigate checksum/test failures before continuing. If Codex is already open: read tasks/M5_CONTINUE.md, tasks/M5_CONTINUE_HANDOFF.md and tasks/M5.md; close M5A first; if PASS implement M5B and complete all final M5 checks; update docs/M5_REPORT.md; do not start M6. No repeated M4-R work.

## 7. After Codex finishes

```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
cat docs/M5_REPORT.md
```

If M5B is implemented, run the planned CLI:

```bash
./build/debug/painter_engine --scene lighting --lighting shadow --shadow-size 1024
```

This command is not currently supported. Provide updated source ZIP and report. Final gate: all existing and new tests, fresh compiler/sanitizer matrix, actual Intel and llvmpipe readbacks/presentation, lifecycle, shadow evidence, timing and allocation measurements. No arbitrary new recovery milestone. Windows, Android, separate queues and other GPUs untested. Previous physical controls 11/11 user-reported, not retested in M5. Proposed CPU rejection policy and continued two-stage gate are engineering choices. Source and package integrity verified; no independent build, GPU or sanitizer execution.
