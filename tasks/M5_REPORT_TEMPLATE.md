# M5 acceptance report

Gate: PASS / INCOMPLETE. M6 not started.

## Environment and source
Date, OS, CPU/GPU/driver, Vulkan version, queue families, compiler/build configuration, source before/final manifests, actual validation settings.

## Acceptance
| Criterion | PASS / FAIL / NOT RUN | Command, expected and observed | Evidence / limitations |
|---|---|---|---|
| M4-R 18 existing tests unchanged | | | |
| M5A CPU lighting math and invalid inputs | | | |
| M5A GPU linear/sRGB Lambert, normals, textured samples | | | |
| M5B sampled depth format and per-frame resources | | | |
| M5B lit/occluded, moved blocker/light, ambient retained, outside coverage | | | |
| Hard shadow resolution checks, self-shadow and draw order | | | |
| Optional PCF (not required) | | | |
| New resource failpoints and cleanup | | | |
| GCC Debug / Release / Clang Debug full suites | | | |
| ASan/UBSan CPU suite | | | |
| Production build and all SPIR-V modules | | | |
| Intel 120-frame runs / llvmpipe 60-frame run | | | |
| Validation and window lifecycle | | | |
| Real screenshots and GPU depth evidence | | | |
| Comparable timing and resource accounting (unsupported timestamps documented) | | | |

## Architecture, light convention and resource lifetime
Describe descriptor layouts, frame slots, passes, barriers, shadow bounds, depth format, bias, sampler/PCF and colour-space handling. Note all decisions and deviations.

## Numerical results
List individual expected/actual linear and encoded values, tolerances and locations. Link evidence. Include shadow-map depth evidence.

## Performance
| Mode | Device | Resolution | Warm-up / samples | Median GPU ms | p95 GPU ms | CPU timing | Allocation bytes |
|---|---|---|---|---|---|---|---|

## Visual artifacts and platform limitations
Record screenshots, any acne or peter-panning, clipping, capability limitations, previous user-reported 11/11 controls and any actually repeated tests. Windows, Android, split queues and other GPU families remain untested unless actually exercised.

## Reproduction commands / unresolved items
List exact commands and blockers. No fabricated results and no M6 work.
