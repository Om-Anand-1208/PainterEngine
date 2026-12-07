# Integrate the reference experiment (uncompiled Vulkan draft)

The reviewed commit is `4219c814dc0d5697c9cbea93cfd67758c0afb0e2`. Copy `m7b_reference_gpu.cpp` into `tests/` and add the diagnostic-only extent branch *before* the existing `GROWTH_DIAGNOSTIC` conditional in `tests/gpu_readback.cpp`:

```cpp
#if defined(GROWTH_REFERENCE_DIAGNOSTIC)
constexpr VkExtent2D extent{1280,720};
#elif defined(GROWTH_DIAGNOSTIC)
constexpr VkExtent2D extent{320,180};
```

Inside `BUILD_TESTING`, after the existing growth motion target, add:

```cmake
foreach(target IN ITEMS m7b_reference_low m7b_reference_high)
  add_executable(${target} tests/m7b_reference_gpu.cpp)
  target_link_libraries(${target} PRIVATE painter_core)
  target_compile_definitions(${target} PRIVATE PAINTER_UV_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/assets/demo/m4/arch_uv_test.glb")
  add_dependencies(${target} painter_shaders)
endforeach()
target_compile_definitions(m7b_reference_high PRIVATE PAINTER_REFERENCE_HIGH=1)
```

Verify exact includes, compiler definitions, diagnostic depth semantics, device limits, shader variant, and CMake placement. This draft uses the existing production diagnostic, not a new renderer. Do not change the production sampler or depth pipeline. The pinned `Textures.cpp` uses nearest mip selection and max LOD .25 for a nonmipped linear sampler, so the reference GLB's `minFilter=9729` selects base mip level under current behavior; verify numerically, don't just assume. Compare identical base image/mesh data and projection. Color reference does not establish shadow accuracy. Add separate receiver and direct shadow-depth tests across 512/1024 and two light directions, plus phase checks; preserve existing v5 receiver tests.

```sh
python3 tasks/m7b_v6_code/make_reference_glb.py assets/demo/m7b-foliage-v6/v6-tree.glb /tmp/v6-base-reference.glb
cmake --build build/debug
VK_LAYER_VALIDATE_SYNC=1 ./build/debug/m7b_reference_low assets/demo/m7b-foliage-v6/v6-tree.glb /tmp/v6-ref 24
VK_LAYER_VALIDATE_SYNC=1 ./build/debug/m7b_reference_high /tmp/v6-base-reference.glb /tmp/v6-ref 24
python3 tasks/m7b_v6_code/reference_eval.py /tmp/v6-ref/ordinary /tmp/v6-ref/coverage /tmp/v6-ref/reference /tmp/v6-ref/metrics
```

Run a short paired test first on Intel and llvmpipe, then the full bounded 240 poses on Intel if resource/time limits permit. Use 4x linear resolution and BOX fractional pixel coverage; test convergence with at least several 8x poses if supported, or report the difference/limits. Reference is finite supersampling, not ground truth. Use same viewport aspect, camera matrices, sample positions, cutoff equality, alpha factor, culling, and geometry. Keep frame names exact. Test empty masks (possible at far views), near-plane clipping and visible-depth ties. Adjacent residual change subtracts the matching reference's change, not optical-flow compensated flicker. No claim that a lower MAE alone proves visually stable foliage. Avoid storing all full-resolution buffers at once. Commit compact metrics and selected masks/frames, not massive raw dumps. No requirement to switch ordinary default; retain opt-in until human review.
