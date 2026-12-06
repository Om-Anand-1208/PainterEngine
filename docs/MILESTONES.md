# Milestones
M0: verify dependencies, build bootstrap, enumerate real GPU and create surface.
M1: Vulkan device/queues, swapchain, resize, synchronization, validation layers, triangle, clean teardown. Handle minimized windows and out-of-date swapchains. Compile shaders in CMake. Document actual test results.
M2: depth buffer, camera, mesh buffers, sphere/plane/rock, baseline lighting, screenshot capture and frame timing. Add automated CPU tests where appropriate.
M3: compare conventional material vs object-space stippled/broken-colour material with controls for mark size, density, palette and lighting. Test movement, distance aliasing, mipmaps, and GPU timing. No full-screen noise as substitute.
M4: original procedural vine and tree assets, mesh/texture export, material profiles, LOD. Build small ruined courtyard scene. Compare to references, iterate.
M5: streaming, profiling, asset editor and mobile capability investigation only after visual acceptance.
