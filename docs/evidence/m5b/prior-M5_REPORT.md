# M5 acceptance report

**Gate: INCOMPLETE.** M5A continuation checks passed, including the requested invalid and degenerate normal cases. M5B has started with sampled-depth format selection and frame-local image storage, but the depth pass, shadow sampling and acceptance tests are not implemented. M6 has not started. The continuation section below supersedes the earlier M5A status and counts; the original entries are retained as historical evidence.

## Environment and source

6 December 2026; Fedora 45; Intel Iris Xe ADL GT2 and Mesa llvmpipe LLVM 23.1.5, Mesa 26.2.8; graphics/present queue family 0. GCC 16.2.1, Clang 23.1.6, Vulkan 1.1 shaders and synchronization validation on Debug GPU runs. The M4-R source manifest verified 60/60 before edits; [baseline](evidence/m5/baseline.log) passed 18/18. There is no Git repository. [Before manifest](evidence/m5/source-before.sha256); [current source manifest](evidence/m5/source-current.sha256), manifest SHA-256 `9444b0b8a3728b1f78e881cfb29ce093b200ee95d2a4e9c56c3861b4bfebd627`.

## Acceptance

| Criterion | PASS / FAIL / NOT RUN | Command, expected and observed | Evidence / limitations |
|---|---|---|---|
| M4-R 18 existing tests unchanged | PASS | Existing 18 tests pass within the 20-test Debug/Release/Clang suites. | [Debug](evidence/m5/m5a-debug.log) |
| M5A CPU lighting math and invalid inputs | PASS for named tests | `lighting_cpu` checks std140 layout, light normalization, front/side/back Lambert, inverse-transpose transform and invalid direction/RGB. | [Debug](evidence/m5/m5a-debug.log); explicit singular-transform and zero-normal production-path tests remain open. |
| M5A GPU linear/sRGB Lambert, normals, textured samples | PASS for named tests | `lighting_gpu` tests front, side, back, ambient-only, neutral, coloured, textured and rotated/nonuniform normal on Intel and llvmpipe with tolerance 3 bytes. | [Intel](evidence/m5/lighting-intel.log), [llvmpipe](evidence/m5/lighting-llvmpipe.log); singular/zero normal cases not exercised. |
| M5B sampled depth format and per-frame resources | NOT RUN | Not implemented. | Shadow mode explicitly reports unavailable. |
| M5B lit/occluded, moved blocker/light, ambient retained, outside coverage | NOT RUN | Not implemented. | No shadow correctness claim. |
| Hard shadow resolution checks, self-shadow and draw order | NOT RUN | Not implemented. | |
| Optional PCF | NOT RUN | Deferred. | Optional. |
| New resource failpoints and cleanup | NOT RUN | Shadow resources do not exist yet. | Existing M4-R failure tests still pass. |
| GCC Debug / Release / Clang Debug full suites | PASS | 20/20 each. | [Debug](evidence/m5/m5a-debug.log), [Release](evidence/m5/m5a-release.log), [Clang](evidence/m5/m5a-clang.log) |
| ASan/UBSan CPU suite | PASS | 13/13 selected CPU tests. | [log](evidence/m5/m5a-sanitizers.log) |
| Production build and all SPIR-V modules | PASS for current modules | `cmake --build build/final-no-tests`; `spirv-val --target-env vulkan1.1` on scene vertex and fragment modules. | No shadow modules exist yet. |
| Intel 120-frame runs / llvmpipe 60-frame run | INCOMPLETE | Intel presented 120 frames each for legacy lighting stage, lit stage, and textured lit arch. | [legacy](evidence/m5/legacy-present.log), [lit](evidence/m5/lit-present.log), [arch](evidence/m5/arch-lit-present.log). These runs preceded the final normal-guard shader refinement; no shadow runs. |
| Validation and window lifecycle | INCOMPLETE | Debug numerical readbacks validated through teardown; XWayland captures closed cleanly. | No new full M5 resize/minimize/restore regression; M4-R results remain separate. |
| Real screenshots and GPU depth evidence | INCOMPLETE | Actual XWayland Intel captures: [legacy](evidence/m5/legacy.png), [lit](evidence/m5/lit.png), [lit arch](evidence/m5/arch-lit.png). | Captures predate the last normal-guard shader refinement; no shadow/depth-map evidence. |
| Comparable timing and resource accounting | NOT RUN | No timing or shadow resource accounting recorded. | No GPU timing claim. |

## Architecture, light convention and resource lifetime

`scene/Lighting.hpp` validates finite nonzero surface-to-light direction and finite nonnegative linear RGB terms with ambient plus direct at most 1 per channel; validation occurs before renderer GPU allocations. It normalizes the direction using double-precision length. `FrameUniform` has an explicitly asserted 112-byte std140-compatible layout: matrix, direction, ambient and direct vec4s. Each existing frame slot writes its uniform only after waiting for its fence; the descriptor is visible to vertex and fragment stages. Texture descriptors and object push constants remain in place. The shader specialization preserves legacy as the default and preserves the previous diagnostic flags. Lit mode computes `base * clamp(ambient + direct * max(dot(N,L),0),0,1)` in linear light; the sRGB texture is decoded by Vulkan and the sRGB output attachment encodes once. Imported singular transforms and zero normals are rejected by the existing importer, but arbitrary built-in or programmatic draw data has not been independently tested for these cases. The shader has a finite/zero guard on the interpolated normal in lit mode; vertex inverse on a singular programmatic transform remains an open concern.

The deterministic lighting stage adds a blocker and a separate receiver to the existing plane, cubes and sphere. The existing camera is used; `--frames` fixes camera movement. Default light is direction `(-.5,.85,.45)` normalized, ambient `(.1,.2,.3)` and direct `(.6,.4,.2)`. CLI accepts `--lighting legacy|lit` and `--scene lighting`, rejects `--scene` with `--asset`, and explicitly rejects `--lighting shadow` until implemented.

## Numerical results

At offscreen pixel (8,8), white front-facing expected `(218,203,188)`, Intel observed `(218,203,187)`; side/back and ambient-only expected `(89,124,149)`, Intel observed `(89,123,149)`. For a rotated, nonuniformly scaled normal with dot 0.5, expected `(170,170,170)`, Intel observed `(169,169,169)`. The nonwhite 128-grey texture expected `(109,102,93)`, Intel observed `(108,101,92)`. See the two readback logs for all actual pixels and tolerance 3. No shadow depth values exist.

## Performance

| Mode | Device | Resolution | Warm-up / samples | Median GPU ms | p95 GPU ms | CPU timing | Allocation bytes |
|---|---|---|---|---|---|---|---|
| Legacy / lit / shadow | Not measured | — | — | — | — | — | — |

## Visual artifacts and platform limitations

The real screenshots linked above are exploratory, not shadow correctness evidence. The user previously reported 11/11 physical controls passing for M4-R; physical M5 controls were not retested. Windows, Android, split queues and other GPU families remain untested. Shadow acne, peter-panning and shadow clipping cannot be assessed before shadow implementation.

## Reproduction commands / unresolved items

```sh
cmake --build build/debug -j3
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/lighting_gpu
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json ./build/debug/lighting_gpu
./build/debug/painter_engine --scene lighting --lighting lit
spirv-val --target-env vulkan1.1 build/debug/shaders/scene.vert.spv
spirv-val --target-env vulkan1.1 build/debug/shaders/scene.frag.spv
```

Implement and verify the light-space pass, per-frame descriptors and synchronization, production shadow sampling, failure paths, lifecycle, depth evidence, shadow screenshots and timing, followed by the full final regression matrix. M6 must not start until the M5 gate passes.


## M5 continuation results — current source

M5A gate: **PASS for the specified continuation tests**. The source before this continuation matched all 63 entries in the previous manifest and the Debug baseline passed 20/20. Current [source manifest](evidence/m5-continue/source-current.sha256) SHA-256 is `9590e78b5d15716cb12d5155db51312732e55ee63f6142c13d35f41f9f1e0cf8`. There is no Git repository.

The shared mesh validator rejects nonfinite normals and lengths at or below `1e-8` or above `1e6`; error messages identify the mesh and vertex. Before swapchain acquisition, `Renderer::draw` checks finite affine models in double precision. Its linear matrix uses 1-norm and inverse 1-norm no greater than `1e6`, and their product no greater than `1e6`, rejecting singular and poorly conditioned matrices. Programmatic reflections remain allowed; the GLB importer's existing policy is unchanged. These limits deliberately reject some extreme transforms previously accepted, to keep float inverse arithmetic bounded. The offscreen diagnostic uses the same draw validation before recording. A fragment normal with maximum component at most `1e-20` or nonfinite uses zero: ambient-only in lit mode and the 0.58 legacy orientation fallback. Valid normals use scaled normalization.

`draw_validation` exercises zero and nonfinite normals, zero-axis and dependent-column matrices, ill-conditioned and extreme matrices, nonfinite and non-affine models, rotation with nonuniform scale, a valid uniform scale and reflection. `renderer_validation` submits invalid programmatic data through mesh admission and the live renderer, checks rejection before image acquisition, then presents a valid frame with the same renderer. On both Intel and llvmpipe the opposing-normal triangle produces ambient-only expected `(89,124,149)`, observed Intel `(89,123,149)`, llvmpipe `(89,124,149)`; legacy fallback expected/observed `(200,200,200)`, tolerance 3. GPU validation reports zero warnings/errors. See [Intel lighting](evidence/m5-continue/intel-lighting.log), [llvmpipe lighting](evidence/m5-continue/llvmpipe-lighting.log), [Intel renderer](evidence/m5-continue/intel-renderer.log), [llvmpipe renderer](evidence/m5-continue/llvmpipe-renderer.log). The initial cancellation fixture used incorrect barycentric weights and failed; the corrected fixture was rerun successfully.

M5B remains **INCOMPLETE**. `selectShadowFormat` checks combined optimal-tiling depth-attachment and sampled-image features and image limits for 512, 1024 and 2048. Both tested devices report D32_SFLOAT for all three. The standalone `ShadowMaps` resource creates two 1024 depth images, views and a nearest sampler, and releases partially acquired resources on destruction. Actual device memory requirements for the two 1024 D32 allocations were Intel **9,469,952 bytes** and llvmpipe **8,388,608 bytes**; logical texel storage is 8,388,608 bytes. These are test allocations, not active rendering resources. They are not connected to the renderer: there is no light-space depth pass, projection, barriers, per-frame descriptor binding, shader visibility or `--lighting shadow` mode. No shadow map readback, shadow correctness, performance comparison, resize/failure injection or shadow captures were run.

Current-source GCC Debug, GCC Release and Clang Debug CTest suites each passed **22/22** ([Debug](evidence/m5-continue/final-debug.log), [Release](evidence/m5-continue/final-release.log), [Clang](evidence/m5-continue/final-clang.log)); the selected Clang ASan/UBSan CPU suite passed **14/14** ([log](evidence/m5-continue/final-sanitizer.log)). `BUILD_TESTING=OFF` compiled, and both current SPIR-V modules validated for Vulkan 1.1. Intel presented 120 frames each for current legacy and lit test stages; llvmpipe presented 60 lit frames ([legacy](evidence/m5-continue/legacy-present.log), [lit](evidence/m5-continue/lit-present.log), [llvmpipe lit](evidence/m5-continue/llvmpipe-lit-present.log)). These do not satisfy the outstanding shadow runs. Current XWayland Intel screenshots: [legacy](evidence/m5-continue/legacy.png), [lit](evidence/m5-continue/lit.png), [textured lit arch](evidence/m5-continue/arch-lit.png); none depicts shadows. Previous 11/11 physical control checks were user-reported for M4-R and not repeated in M5.

The next required work is to connect the per-frame resources to a bounded fitted light-space depth pass, implement synchronization and production shader visibility, then run the original M5B independent GPU, lifecycle, resource-failure, screenshot and timing checks and full final matrix. No M6 work has been started.

## M5B integration checkpoint (in progress)

M5 remains **INCOMPLETE**; M6 not started. The production renderer now has a hard-shadow path. `shadowProjection` fits a padded bounding sphere around every transformed mesh AABB, uses the surface-to-light direction and an alternate up axis near vertical; it is independent of the camera. The depth pass uses two per-frame D32 images, clears to 1 and stores, a 128-byte vertex push constant (light matrix and model), a nearest sampler, depth-read-only final layout, and external full-frame dependencies from previous fragment reads to depth writes and from early/late depth writes to fragment reads. The main pass uses an additional shadow descriptor, returns lit outside the light volume and applies a fixed 0.0015 receiver-depth bias to direct light only. Resources are outside swapchain recreation. Legacy and existing diagnostics retain their own shader path. `--lighting shadow --shadow-size 512|1024|2048` selects the path.

On Intel Iris Xe, the 1024 shadow lighting stage presented 120 frames with synchronization validation enabled and no Vulkan validation messages ([log](evidence/m5b/shadow-intel.log)); the actual [shadow screenshot](evidence/m5b/shadow.png) and [lit comparison](evidence/m5b/lit.png) show cast shadows. The capture shows striping/acne on the blue cube and artifacts on the sphere; this is not a final visual acceptance claim. A comparison recorded 17,617 differing pixels. llvmpipe presented 60 shadow frames ([log](evidence/m5b/shadow-llvmpipe.log)).

The `shadow_gpu` production-path readback passes on Intel and llvmpipe at 512 and 1024: a white occluded pixel expected `(89,124,149)` (ambient retained), a directly lit pixel expected `(218,203,188)`, a grey-textured occluded pixel expected `(40,59,72)`, and removing or moving the blocker restores direct light. It also checks outside-volume lighting and distinct-depth reversed order. Tolerance is 3 bytes; exact observations are in [Intel](evidence/m5b/shadow-gpu-intel.log) and [llvmpipe](evidence/m5b/shadow-gpu-llvmpipe.log) logs. A CPU test checks transformed AABB corners and near-vertical light. Current GCC Debug suite passed 24/24 ([log](evidence/m5b/final-debug.log)).

Mandatory M5B work remains: investigate/resolve visible acne and bias tradeoffs, test changed-light and camera-motion behavior, capture actual shadow-map depth, inject failure at all new resource boundaries, exercise shadow resize/minimize/restore and frame-slot lifecycle, and complete the final compiler/sanitizer/build/SPIR-V/presentation matrix, current screenshots for all required modes, GPU performance and memory accounting. The above is a checkpoint, not a final pass or full M5 acceptance.
