# M2 acceptance checklist

- [ ] GCC Debug and Release, Clang Debug build using existing project conventions; shaders pass spirv-val; CPU-side geometry/math checks pass (indices in range, finite transforms, camera/projection sanity).
- [ ] Real Intel Iris Xe run presents at least 120 frames with synchronization validation enabled, zero validation warnings/errors; record command, output and selected GPU. Software llvmpipe smoke test separately presents at least 60 frames if available.
- [ ] Actual screenshot of plane, cubes, and sphere with distinct transforms and clearly correct depth occlusion; perform a depth test with overlapping objects and reversed draw order. Screenshot alone does not establish synchronization correctness.
- [ ] Camera movement/rotation, speed and focus/capture behavior work on native Wayland when interactive testing is available; document manual vs automated tests. Test resize, minimize/restore and clean exit on supported backends, including XWayland if available. Keep existing M1 regression checks.
- [ ] No resource lifetime or synchronization warnings during repeated resize, shutdown or supported failure paths. Per-frame/per-image depth and camera resource ownership documented. No per-frame vkDeviceWaitIdle introduced.
- [ ] Provide reproducible build, launch, smoke-test and shader-validation commands; update README and docs/STATUS.md. Document memory strategy, pipeline state, matrix conventions, remaining resize stalls, unsupported feature paths and untested platforms. No fabricated results.

M2 scope excludes glTF/texture import, production lighting, shadows, painterly shaders, asset generation, editor and gameplay. Those follow in later milestones.
