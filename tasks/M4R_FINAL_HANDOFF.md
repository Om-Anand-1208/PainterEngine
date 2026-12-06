# PainterEngine — M4-R final closeout

## 1. Next step
Do not start M5 yet, and do not restart M4-R. The latest uploaded source, `M4R_REPORT.md`, GPU readback implementation, importer tests and material system were reviewed statically. A targeted final closeout is needed, not another broad recovery. From now on the complete response is Markdown in the Codex ZIP, not a Word document.

| Milestone | Status |
|---|---|
| M0 – Native engine | Complete |
| M1 – Vulkan renderer | Complete |
| M2 – 3D rendering | Automated checks passed; physical input pending |
| M3 – Asset pipeline | Final acceptance pending |
| M4 – Textures and materials | Implemented |
| M4-R – Stabilization | Final acceptance pending |
| M5 – Lighting and shadows | On hold |
| M6 – Painterly rendering | On hold |
| M7–M12 | Planned |

## 2. Reported verification

| Build | Passed |
|---|---:|
| GCC Debug | 13/13 |
| GCC Release | 13/13 |
| Clang Debug | 13/13 |
| Clang ASan/UBSan CPU | 9/9 |

Actual GPU readback on Intel Iris Xe and llvmpipe verifies the exercised UV, sRGB, wrapping, filtering, mip and distinct-depth cases. The report records zero validation warnings/errors for these debug runs. Counts are reported results, not independent executions here.

## 3. Arch discrepancy

| Fixture | Changed pixels |
|---|---:|
| Original UV arch | 403 |
| Staggered UV arch | 1 |
| Original stone arch | 401 |
| Staggered stone arch | 1 |

The UV difference decreased by 99.75%. CPU projection found tied nearest intersections at all 403 original UV pixels. This strongly supports coplanar overlap; it does not constitute per-block GPU proof. Preserve LESS depth comparison unless tests establish a production defect.

Original uploaded masks (white/marked pixels indicate differences; not new captures):

![Original UV difference mask](m4r_final_evidence/uv-order-diff.png)

![Staggered UV difference mask](m4r_final_evidence/uv-stagger-diff.png)

![Original stone difference mask](m4r_final_evidence/stipple-order-diff.png)

![Staggered stone difference mask](m4r_final_evidence/stipple-stagger-diff.png)

## 4. What Codex must finish

| Priority | Remaining work | Success condition |
|---|---|---|
| 1 | M3 malformed and overflow checks | Specific rejection reasons and bounded arithmetic tests, no huge allocations |
| 2 | Arch per-block GPU proof | Identify winning IDs and GPU depths at changed pixels; explain staggered pixel |
| 3 | PNG colour policy and cleanup | Accepted sRGB cases verified, unsupported profiles rejected or explicitly supported; failure paths tested |
| 4 | Nonuniform mip/filter coverage | Independent expected texel values, min/mag and direct per-level checks |
| 5 | Resource and regression tests | Automated counters, bounded failure injection and all final-source builds |

Concrete source findings: `tests/gpu_readback.cpp` currently uses a 16x16 offscreen target and uniform white odd-sized mip inputs. `tests/glb_rejections.py` invokes `painter_engine`, and some count-limit cases can be rejected before the desired branch. `src/scene/MeshPacking.cpp` has signed/unsigned range guards but near-limit arithmetic has not been tested independently. `src/scene/Material.cpp` uses simplified libpng RGBA output without a defined colour-profile policy and increments image-budget accounting before vector insertion. These are static findings, not reproduced failures. Narrow sRGB-only policy is proposed for original assets; full ICC support is unnecessary for this milestone. Vulkan linear blits do not necessarily compute ideal area averages for arbitrary odd dimensions.

References: [Vulkan copies](https://docs.vulkan.org/spec/latest/chapters/copies.html), [Vulkan sampling](https://docs.vulkan.org/spec/latest/chapters/textures.html), [PNG specification](https://libpng.org/pub/png/spec/iso/index-object.html).

## 5. Commands

Download `PainterEngine-M4R-Final-Codex.zip` to Downloads. It contains only new task Markdown files and prior evidence masks; no source replacement. No new Linux packages required upfront.

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then git status --short; else echo 'No Git repository'; fi
unzip -n "$HOME/Downloads/PainterEngine-M4R-Final-Codex.zip"
cmake --build build/debug
./build/debug/painter_engine
```

Physically test click capture, WASD, mouse rotation, Space/Ctrl, Shift, Esc release then Esc again to exit, focus switching, resize, minimize and restore. Report actual observations to Codex; do not claim a pass without testing.

```bash
set -o pipefail
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure 2>&1 | tee /tmp/painter-m4r-final-baseline.log
codex "$(cat tasks/M4R_FINAL.md)"
```

If CTest fails, retain the log and tell Codex to resolve it. If Codex already running: `Read tasks/M4R_FINAL.md and tasks/M4R_FINAL_HANDOFF.md. Execute only the remaining M4-R acceptance work, preserve successful tests, and stop with docs/M4R_FINAL_REPORT.md. Do not start M5.`

After Codex finishes:

```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/gpu_readback
cat docs/M4R_FINAL_REPORT.md
```

The report must include all gate evidence, fresh counts, exact device, expected/actual pixels, validation through teardown and any unresolved cases. See `M4R_FINAL.md` and `M4R_FINAL_REPORT_TEMPLATE.md`. Physical input and unsupported platforms remain separately tracked. Send the report and updated source ZIP for review. Do not start M5 automatically. If the gate is complete, next milestone will be lighting and shadows; if not, address the specific remaining blocker, not a new sprawling recovery.

## 6. Verification and limitations
I inspected the uploaded archive, report, source and tests, copied the original difference masks and checked the new ZIP. I did not compile or run the engine, reproduce GPU results, or independently execute the sanitizer suite. The final closeout name, diagnostic approach, finite boundary-testing strategy and narrow PNG profile policy are proposed engineering decisions. Hardware results remain based on your report. No full ICC system, mobile work, or new rendering features are requested.
