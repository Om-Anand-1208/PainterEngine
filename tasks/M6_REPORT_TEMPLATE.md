# M6 report — experimental painterly renderer
Gate: PASS / INCOMPLETE (specified Linux scope)

## Source and environment
Source manifest/hash; compiler, Vulkan/Mesa/driver, GPU, display server, build mode, resolution and command lines.

## Checkpoints
| Criterion | PASS / FAIL / NOT RUN | Expected/observed, tolerance | Evidence |
|---|---|---|---|
| M6A production surface shader and neutral identity | | | |
| M6A CPU/GPU local anchoring, deterministic seeds, distance filtering | | | |
| M6B stone/foliage/wood/neutral profiles and independent material identity | | | |
| M6B art scene and imported arch | | | |
| M6C textured, lighting/shadow, depth and invalid-input controls | | | |
| M6C visual sweep and close/mid/far/grazing evidence | | | |
| M6C resource accounting/failure recovery | | | |
| Existing 25 tests and added tests, all compiler configurations | | | |
| CPU sanitizer suite | | | |
| Production build and SPIR-V | | | |
| Intel/llvmpipe presentation and validation | | | |
| Native Wayland/XWayland lifecycle | | | |
| Matched performance runs | | | |

## Implementation
Shader algorithm, seed and coordinate conventions, profiles, linear colour math, footprint filtering, CPU/GPU layout, resource lifetime, default compatibility. Explain exact shader operations and limitations.

## Numerical GPU results
Coordinates, camera and object transformations, expected and observed RGB/ROI statistics, tolerances and device. Include actual evidence links.

## Benchmarks
| Mode | Run | GPU | Extent | Warmup/samples | Median GPU ms | p95 GPU ms | CPU timing | Allocations |
|---|---|---|---|---|---|---|---|---|
| standard lit | | | | | | | | |
| painterly lit | | | | | | | | |
| standard shadow | | | | | | | | |
| painterly shadow | | | | | | | | |

## Visual evidence and limitations
Paired captures, zooms, movement evidence, texture attachment, aliasing, seams, style limitations, performance variance, manual user checks. Explain what has not been tested. Do not claim M7 work.
