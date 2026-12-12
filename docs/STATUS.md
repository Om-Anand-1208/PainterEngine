# R5 authored-art pipeline — experimental and incomplete

The user liked the new rocks but identified floating-looking plants, a flat green grassland, too little pond sand and pixelated shadows. A normal Android launcher start now opens the authored scene and honours the saved quality preset's shadow size. The user clarified that the plant problem is a visible gap from above between leaves and branches. In the authored scene, 48 historical plant instances are replaced with connected growth, and green petioles extend into the painted leaf texture's opaque region. New Galaxy top-view captures, short GPU timings and hashes are in [M8C_R5_AUTHORED_REPORT.md](M8C_R5_AUTHORED_REPORT.md). The revised visual result awaits user review. Shadows still look coarse; an experimental shoreline fit was reverted after it failed the visual check. Finished shoreline/vegetation, grounded architecture and underwater art remain outstanding. Latest installed debug APK is also in `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`.

# M8C-R5 art continuation — experimental; art pass incomplete

The separate jungle-r5-art scene runs on Galaxy M05 and includes a revised backdrop, extra gate masonry, plants and underwater fragments. Matched screenshots still fall well short of the private visual target; detailed foliage, mountains, architecture, underwater art and user review remain open. See [M8C_R5_ART_REPORT.md](M8C_R5_ART_REPORT.md).

# M8C-R5 — terrain-only checkpoint (incomplete)

An explicit R5 candidate uses a 1024² offline blended terrain atlas. A matched Galaxy comparison shows a smoother sand-to-grass transition and a synthetic enter/dive/resurface walkthrough passed; the broader mountain, jungle, temple and underwater art pass is still outstanding. User visual approval, R5 lifecycle and complete regression coverage remain open. See [M8C_R5_REPORT.md](M8C_R5_REPORT.md).

# M8C-R4 — impact ripples and wind (experimental; visual review pending)

The R4 lake now emits bounded impact, wading and swimming ripples whose intensity responds to movement and fall speed. A scene-configured wind direction animates surface bands, normals and painted colour drift. Galaxy M05 checks covered the controller, a production-path enter/dive/surface walk, and calm/breeze/windy screenshot comparison; the user has not yet reviewed this build's ripple strength or wind appearance. Wind is not live weather and water remains an opaque shader approximation, not fluid physics or refraction. No 15-minute run or desktop tests were performed; no full engine regression was run. The latest debug APK is in `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`. See [M8C_R4_WATER_REPORT.md](M8C_R4_WATER_REPORT.md). No M8D work has begun.

# M8C-R4 — terrain-specific water styles (experimental)

The user liked all three generated water directions for different environments. Clear, jade and bright are selectable material overrides in the existing R4 lake, alongside the legacy control; no automatic biome assignment is implemented. Matched Galaxy captures and a phone-side texture-border check passed, and the rejected droplets were removed while the entry ring remains. Full visual approval, final regression coverage, water transparency and physics remain open. See [M8C_R4_WATER_REPORT.md](M8C_R4_WATER_REPORT.md).

# M8C-R4 — jungle lake and water iteration (partial; not artistically accepted)

The separate R4 lake has a terrain-intersecting shoreline, depth-aware wading and swimming, and selectable stylized water materials. The user liked the entry ring and rejected the droplets, which are disabled. Impact/wade/swimming response and scene wind have since been added; latest phone results and limitations are in [M8C_R4_WATER_REPORT.md](M8C_R4_WATER_REPORT.md). User visual review of the latest ring and wind appearance, lifecycle checks and full regression remain open. Earlier Medium GPU time exceeded the 30 FPS budget and is historical. No M8D work has begun.

# M8C-R3 — experimental jungle lake (not artistically accepted)

A larger mountain-ringed jungle lake, scattered ruins, surface mist and a first kinematic swimming/diving prototype run in the existing Vulkan/Android application. GCC Debug and Release passed 73/73 tests; synthetic Galaxy M05 input verified lake entry, diving and resurfacing. The new scene, physical controls, water quality and lifecycle still need user review. Water is not a full fluid simulation. Previous assets and modes remain available. Details, screenshots, sources and user directions are in [M8C_R3_REPORT.md](M8C_R3_REPORT.md). No M8D work has begun.

# Current checkpoint: M8C-R2 material and shading studies (experimental)

Original offline Blender rock and wood ramp bakes, matched native material controls, opt-in anime tone and PCF4 shadows, a research-only layer and a UV-baked stone segment are under review. A finished artistic environment and user visual approval remain outstanding; see [M8C_R2_REPORT.md](M8C_R2_REPORT.md). No M8D work has begun.

# Current checkpoint: M8C art-first (partial; not accepted)

A new original stone monument study and CC0 material control have been built and Vulkan-rendered. The result is still too basic; the requested playable art environment, foliage, flowers, waterfall and user visual approval remain open. The experimental APK adds an optional isolated study while preserving older scenes. No M8D has started. See [M8C_ART_REPORT.md](M8C_ART_REPORT.md).

# Current checkpoint: M8Q recovery (experimental; acceptance incomplete)

Ordinary quality changes now replace scene and shadow resources transactionally without replacing the native swapchain. Intel and llvmpipe failure injection, GPU readback, Android lifecycle and saved preferences were exercised on the final APK; the user confirmed pinch, movement, RUN/JUMP, preset changes while zoomed, and lock/unlock on the final build; the earlier build also received a two-orientation physical check. Android injection of a candidate allocation failure, rotated numerical readbacks and final-APK sustained tests remain open. See [M8Q_RECOVERY_REPORT.md](M8Q_RECOVERY_REPORT.md). AUTO remains unavailable; M8C has not started.

# Previous checkpoint: M8Q graphics quality (experimental; acceptance incomplete)

Four quality presets, native HUD controls, actual scaled offscreen scene rendering, separate timing instrumentation and a 30/60 cap are implemented and exercised on Linux and the Galaxy M05. The 14-case comparison, screenshots, synthetic pinch/recovery, a 60-second Medium/30 FPS run and a user-run 900-second test (mostly Ultra/60 FPS) are recorded in [M8Q_REPORT.md](M8Q_REPORT.md). Current-build physical gestures and remaining rendering/failure-path acceptance tests are pending; adaptive resolution is unavailable. M8C has not begun.

# Previous checkpoint: M8B first-person and environment (experimental)

First-person pinch, the pool courtyard and opt-in daylight, water and clouds run on the Galaxy M05. Automated gesture, GPU and regression results are in [M8B_REPORT.md](M8B_REPORT.md). Physical pinch review, both landscape orientations, final-build sustained testing and human artistic approval remain open. No M8C work has begun. Earlier checkpoints follow.

# Current checkpoint: mobile jump control (experimental)

A JUMP button and grounded jump/landing are available in the Android exploration build. The Galaxy M05 passed automated third- and first-person jump checks; see [MOBILE_JUMP_REPORT.md](MOBILE_JUMP_REPORT.md). No M8B work has begun. Earlier checkpoints follow.

# Current checkpoint: M8 mobile exploration (experimental)

Android exploration and same-process surface recovery have been tested on the Galaxy M05. The user confirmed the controls worked. A subsequent user-run 900.1-second thermal test completed on the earlier build. The jump build has not had a 15-minute run; broader lifecycle and collision checks, and artistic approval remain open; see [M8_MOBILE_CONTINUE_REPORT.md](M8_MOBILE_CONTINUE_REPORT.md). No M8B work has begun. Earlier checkpoints below are historical.

# Current checkpoint: M8 mobile (experimental)

The first arm64 Android APK runs the existing Vulkan renderer on a Galaxy M05; device capabilities, measurements and outstanding checks are in [M8_MOBILE_REPORT.md](M8_MOBILE_REPORT.md). Android is the primary product target. The 15-minute thermal run was stopped early after 375.7 seconds; seamless surface recovery and human input testing remain incomplete. M7B/M8A artistic approval and Android lifecycle acceptance remain open; no M8B work has begun. Earlier checkpoint headings below are historical.

# Previous checkpoint: M7B v6 (experimental)

The original v6 candidate, branch-collar and courtyard iteration, and supersampled camera/light-space GPU comparisons are available in [the v6 report](M7B_V6_REPORT.md). Human visual approval, manifold branch junctions and broader platform validation remain open. M8 has not started. Earlier sections below are historical.

# Current checkpoint: M7B spatial growth (partial)

V5 spatially grown trees, a small original courtyard and GPU motion/coverage diagnostics are available. Human visual approval, supersampled coverage reference and broader hardware validation remain open. See [M7B growth report](M7B_GROWTH_REPORT.md). M8 has not started. Earlier sections below are historical.

# Current checkpoint: M7B foliage refinement (partial)

V4 original foliage and pale stone experiments and a restricted opt-in coverage mip upload are available. GPU checks and stress measurements are recorded in [the refinement report](M7B_FOLIAGE_REFINE_REPORT.md). The artwork, moving-view behavior and human visual review remain incomplete. M8 has not started. Earlier sections below are historical.

# Current checkpoint: M7B foliage experiment (incomplete)

Original experimental tree, atlas, wall vine and courtyard are available. Human visual acceptance and foliage-specific coverage-preserving mipmaps remain open; ordinary GPU mipmaps lose all retained atlas texels at 8×8 and below on both tested drivers. See [M7B foliage report](M7B_FOLIAGE_REPORT.md) for current evidence, test status and limitations. M8 has not started. Historical sections below record earlier milestones.

# M0 and M1 verification

Tested on 6 December 2026 on Fedora Linux 45 Budgie, kernel 7.3.6, in a Wayland session with XWayland available. The hardware run selected **Intel Iris Xe Graphics (ADL GT2)**, PCI ID `8086:46a8`, using Mesa 26.2.8. A separate run selected llvmpipe (LLVM 23.1.5). Both advertised Vulkan 1.4.354. The application requests Vulkan 1.1.

![800 by 600 frame captured from the Intel-backed XWayland window after resize, minimize and restore](evidence/m1-iris-xe.png)

## Environment and original bootstrap

`lspci -nn` identified the Intel integrated GPU. `vulkaninfo --summary` enumerated the Intel and CPU devices, Vulkan loader 1.4.350 and Khronos validation 1.4.363. The summary also printed loader warnings about display-property entry points on an ICD. The SDL window-surface tests below completed on both drivers.

| Component | Installed and tested |
| --- | --- |
| Compiler | GCC 16.2.1 and Clang 23.1.6 |
| Build | CMake 4.3.0, Ninja 1.13.2 |
| Platform | SDL 3.4.22 |
| Shaders | glslang 16.6.0, SPIRV-Tools 2026.4 |

Before editing the scaffold, the following commands built and ran its original `main.cpp`. It created the Vulkan instance and SDL surface, printed both device names, and exited with status 0 on a window-close request. That version stopped at enumeration.

```sh
cmake -S . -B build/bootstrap -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/bootstrap
SDL_VIDEO_DRIVER=x11 ./build/bootstrap/painter_engine
```

## Renderer architecture

1. **Startup.** SDL supplies the window-system instance extensions and creates the surface. Debug requests validation explicitly and installs a callback for warnings and errors, including instance creation and destruction. An error increments a counter that survives renderer teardown.
2. **Device selection.** A candidate must support Vulkan 1.1, graphics and presentation for the actual surface, `VK_KHR_swapchain`, at least one surface format and present mode, and colour-attachment images. Candidates rank by device type, with a shared graphics/present family breaking ties. The renderer creates both queues if their families differ and uses concurrent sharing for those swapchain images.
3. **Swapchain.** The renderer prefers an sRGB BGRA or RGBA surface format, chooses a supported composite alpha mode and uses FIFO presentation. It requests one image above the minimum, capped by the surface maximum. A fixed surface extent takes precedence. Otherwise it clamps the drawable size in pixels to the allowed range.
4. **Draw.** The vertex shader generates three positions and colours from the vertex index. The fragment shader writes the interpolated colour. A single colour render pass clears the target and transitions it for presentation. Viewport and scissor match the current swapchain extent.
5. **Synchronization.** Two frame slots each own one command buffer, acquisition semaphore and submission fence. The renderer waits for the slot before reuse and resets the fence immediately before submission. Each swapchain image owns its render-finished semaphore. Reacquiring that same image and waiting on its acquisition semaphore orders the next signal after the prior presentation wait. [Khronos synchronization guide](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html)
6. **Resize and shutdown.** SDL pixel-size changes and Vulkan suboptimal/out-of-date results schedule recreation. A successful suboptimal acquisition still goes through submission and presentation. A finite acquisition timeout returns control to SDL. Hidden, minimized or zero-pixel windows sleep on SDL events. Rebuilding drains the device and outstanding presentation fences, then replaces the swapchain, views, framebuffers and format-dependent pipeline. At shutdown these resources and the frame slots are destroyed before the device, surface, debug messenger, instance and window.

## Build and test results

Commands below run from the engine source root. The bounded runs returned status 0, including teardown. Debug runs using `VK_LAYER_VALIDATE_SYNC=1` produced zero validation warnings or errors on this machine. An initial run used the deprecated `VK_LAYER_ENABLES` setting and produced a configuration warning. Repeating with the current setting removed that warning.

| Check | Observed result |
| --- | --- |
| Intel, native Wayland, Debug | 120 frames, 1600 × 900 drawable, four images, FIFO, graphics/present family 0, present fences enabled |
| Intel, XWayland, Debug | Resized from 1280 × 720 through 960 × 540, 640 × 480, 1024 × 600 and 800 × 600. Logged suspension on minimize, resumption on restore and a new 800 × 600 swapchain. Window-close request exited cleanly after 78 frames in the captured run. |
| Visual check | Captured the restored XWayland client externally and inspected the image above. At 800 × 600, RGB samples were (31, 41, 55) in the clear region, (248, 199, 132) near the apex, (137, 211, 225) near the lower left and (225, 136, 185) near the lower right. |
| Software, native Wayland, Debug | Forced the llvmpipe ICD. The device log confirmed llvmpipe and 60 presented frames. |
| Intel, native Wayland, Release | 60 frames from a working directory outside the build tree, loading both shaders beside the binary |
| Build and shader checks | GCC Debug and Release built. A repeat Debug build had no work. Both binaries from the shader compiler passed `spirv-val` for Vulkan 1.1. Clang Debug built with Ninja Multi-Config and loaded shaders from the configuration-specific directory. |
| Repeatable CTest smoke test | GCC Debug, GCC Release and Clang Debug each passed 1/1 display tests. |
| Partial initialization | An isolated copy of the Debug binary with only the vertex shader exited 1, printed the missing fragment shader path and produced no validation diagnostic during cleanup. |
| Missing debug layer | Hiding the Khronos layer for one process produced exit 1 and the diagnostic `Debug requires VK_LAYER_KHRONOS_validation`. |

### Reproduce the checks

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
spirv-val --target-env vulkan1.1 build/debug/shaders/triangle.vert.spv
spirv-val --target-env vulkan1.1 build/debug/shaders/triangle.frag.spv
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug -V
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
    VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json \
    ./build/debug/painter_engine --frames 60
SDL_VIDEO_DRIVER=x11 VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine
```

For the final command, resize, minimize, restore and close the window. The recorded test requested these actions with an external X11 client, activated the minimized window through the window manager and captured the restored client with ImageMagick. The llvmpipe manifest path above is specific to this Fedora installation.

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release
ctest --test-dir build/release --output-on-failure
engine_dir="$PWD"
(cd /tmp && "$engine_dir/build/release/painter_engine" --frames 60)

cmake -S . -B build/clang -G 'Ninja Multi-Config' -DCMAKE_CXX_COMPILER=clang++ \
    '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wno-missing-field-initializers'
cmake --build build/clang --config Debug
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/clang -C Debug --output-on-failure
```

These two negative checks each expect exit status 1. Use a fresh temporary directory for the incomplete shader deployment.

```sh
shader_test_dir=$(mktemp -d)
mkdir "$shader_test_dir/shaders"
cp build/debug/painter_engine "$shader_test_dir/"
cp build/debug/shaders/triangle.vert.spv "$shader_test_dir/shaders/"
VK_LAYER_VALIDATE_SYNC=1 "$shader_test_dir/painter_engine" --frames 1
VK_LOADER_LAYERS_DISABLE=VK_LAYER_KHRONOS_validation ./build/debug/painter_engine --frames 1
```

## Remaining limitations

- Runtime coverage is Linux on one physical GPU and one software driver. Both used unified graphics/present queues, an sRGB surface and the optional maintenance extension. Split queue families, alternative surface formats, the base-Vulkan retirement path, Windows and Android are unverified. Resize and restore were directly observed. Individual driver-generated out-of-date and suboptimal return codes were not forced.
- Resize drains the device and rebuilds the pipeline. This can stall interactive resizing. Devices exposing `VK_EXT_swapchain_maintenance1` and the corresponding feature use explicit presentation fences. Other devices use the conventional device-idle fallback, whose presentation-retirement guarantee is weaker. [Khronos discussion of shutdown](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html)
- Device loss and surface loss terminate with a diagnostic. The display smoke test requires a working window system. It checks presentation and validation status. Pixel inspection was a separate check.
- Rendering currently covers one colour attachment and one draw. Depth, camera, meshes and frame timing belong to M2. Painterly materials and world-building are later milestones.

## Licenses

The build uses installed system components. The original shaders and triangle require no third-party assets. Fedora reported these license expressions via `rpm -q --qf '%{NAME} %{LICENSE}\n'` for the packages tested.

| Package | Fedora license expression |
| --- | --- |
| SDL3, SDL3-devel | Zlib AND MIT AND Apache-2.0 AND Unlicense AND LicenseRef-Fedora-Public-Domain |
| vulkan-headers, vulkan-loader, vulkan-validation-layers, spirv-tools, ninja-build | Apache-2.0 |
| glslang | BSD-2-Clause AND BSD-3-Clause AND GPL-3.0-or-later AND Apache-2.0 |
| cmake | BSD-3-Clause AND MIT-open-group AND Zlib AND Apache-2.0 |

# M2 native 3D foundation

Tested on 6 December 2026. The scene contains a checkerboard plane, three independently transformed cube instances and a sphere. The sphere overlaps the centre cube. The following frame was captured from the Intel-backed XWayland client after resize and minimize/restore.

![M2 scene captured on Intel Iris Xe](evidence/m2-iris-xe.png)

## Architecture and resource ownership

- `scene/Scene` generates and validates indexed positions, normals and colours. Draw items contain a mesh identifier, model matrix and tint. The cube mesh is reused across three instances. Triangles have outward winding and use back-face culling.
- `scene/Camera` uses a right-handed, Y-up world. GLM matrices are column-major and multiply column vectors as projection × view × model. The perspective projection uses Vulkan zero-to-one depth, a single projection Y flip, and a positive-height viewport. The near and far planes are 0.25 and 120.
- `render/Buffer` owns dedicated Vulkan allocations. Mesh data is copied through a host-visible staging buffer into device-local vertex and index buffers once at startup. Host-coherent memory is preferred. For non-coherent memory, writes flush the whole mapped allocation. The startup transfer has a vertex-input barrier and waits for the graphics queue before releasing staging.
- Each of the two frame slots owns a persistently mapped camera uniform buffer and descriptor set. The slot fence is waited before rewriting its uniform. A model matrix and tint are supplied in an 80-byte vertex-stage push constant per draw.
- The selected device must support a D32 or D16 depth format. Each swapchain image has its own depth image, memory and view, used with its colour framebuffer. Reacquisition and the render-pass dependency order reuse. Depth clears to 1, uses LESS testing and enables writes. Extent-dependent attachments and pipeline are rebuilt after the device and present operations drain.
- Mouse motion and pressed keys are collected by the SDL window. A click captures, Escape releases, and focus loss clears input and releases capture. Movement is frame-time based, normalised and capped at 50 ms per update. The bounded `--frames` mode keeps a deterministic camera. `--reverse-draw-order` reverses scene draw items for depth checks.

The M1 swapchain, queues, validation and bounded presentation path remain in use. The old shader-defined triangle has been replaced by the scene and its smoke test.

## M2 verification

The following checks completed with status 0. Debug GPU checks set `VK_LAYER_VALIDATE_SYNC=1`, and the engine logs contained zero Vulkan validation warnings or errors.

| Check | Observed result |
| --- | --- |
| Intel hardware, native Wayland | Intel Iris Xe, 120 frames, 1600 × 900, four swapchain images, D32 depth, graphics and present family 0 |
| Software, native Wayland | Forced llvmpipe, 60 frames |
| GCC Debug, GCC Release, Clang Debug | Each built and passed both CPU and 60-frame CTest checks |
| SPIR-V | Both scene stages passed `spirv-val --target-env vulkan1.1` in each build |
| Depth and resize | XWayland captures at 960 × 600 with normal and reversed draw order matched pixel for pixel. Four resizes, minimize, restore and close completed in both runs. |
| Native Wayland lifecycle | A separate GNOME Shell headless compositor drove window resize, minimize, restore and close on the Intel GPU. The compositor reported successful operations and the engine exited cleanly. |
| Camera | CPU checks cover projection, normalized movement, boost, time clamp and pitch. An SDL event-injection test on the native Wayland window exercised all movement directions, relative look, capture, recapture, focus-loss release and resize. The relative mouse mode API was active. Physical input interaction was not independently verified. |
| Failure paths | Missing fragment SPIR-V and unavailable validation layer each exited 1 with an explanatory message. An invalid frame count exited 1 with usage. The missing shader cleanup produced no validation messages. |

The first reversed-order comparison differed at one cube-floor contact pixel. Changing the near plane from 0.1 to 0.25 increased depth precision. The repeated capture matched exactly. The automated desktop input check injects SDL events into the application, so it does not establish physical keyboard and mouse delivery through the compositor.

## Commands

Run from the source root with an active graphical session.

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug -V
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/desktop_controls
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json \
  ./build/debug/painter_engine --frames 60
spirv-val --target-env vulkan1.1 build/debug/shaders/scene.vert.spv
spirv-val --target-env vulkan1.1 build/debug/shaders/scene.frag.spv
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release
ctest --test-dir build/release --output-on-failure
cmake -S . -B build/clang -G 'Ninja Multi-Config' -DCMAKE_CXX_COMPILER=clang++
cmake --build build/clang --config Debug
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/clang -C Debug --output-on-failure
```

The llvmpipe manifest path is specific to this system. For an interactive depth comparison, start once normally and once with `--reverse-draw-order`, capture the same window size and compare the images before moving the camera.

## Limitations

The tested systems used one integrated GPU and one software driver, both with a unified graphics/present queue and present fences. Split queue families, alternate depth formats, non-coherent host memory, presentation without the maintenance extension, Windows and Android remain untested. Resize still waits for device idle and can stall. Driver-generated out-of-date and suboptimal return codes were not forced. Surface and device loss terminate with an error. Native Wayland minimize/restore was performed by a separate headless compositor, and physical input was not verified.

# M3 mesh and asset pipeline

M3 is in progress pending broader importer acceptance coverage. The current code loads the included original `assets/demo/ruined_arch.glb` and keeps the M2 scene as the default. The supplied `tasks/m3_tools/make_arch_fixture.py` generates the fixture. It contains one shared cube mesh and 19 transformed instances.

![Imported arch rendered on Intel Iris Xe](evidence/m3-iris-xe.png)

The importer uses vendored cgltf v1.15 at commit `360db1a95480fe102ae9c69b27c5d101167ff5ba`, MIT license. See `third_party/cgltf/README.md` and `LICENSE`. The registry owns mesh geometry, local bounds and source name. Built-in and imported meshes are packed into device-local buffers once at startup. The renderer logs geometry counts and bytes, and recreating the swapchain does not reupload them.

The supported path is embedded GLB geometry, triangle lists, float positions and normals, optional UVs and float or normalized integer colours, indexed or non-indexed primitives, and matrix or TRS nodes. Material base colour is used as a tint. Other material properties and textures are ignored as a geometry-only fallback. Transparent and double-sided materials, nonopaque vertex colours, singular or reflected transforms, required extensions, animation, skins, sparse accessors and compressed geometry are rejected. The importer limits files to 64 MiB, nodes to 10,000, hierarchy depth to 128, and total decoded vertices and indices to one million and three million. The current automatic camera fit rejects assets whose bounding radius exceeds 30 world units.

The following tests were performed on the Fedora environment described above.

- On native Wayland, the Intel Iris Xe presented 120 imported-scene frames with synchronization validation enabled and no Vulkan validation output. It reported 19 instances, one mesh, 24 vertices, 36 indices and 1,200 GPU geometry bytes.
- The llvmpipe software driver presented 60 imported-scene frames with synchronization validation enabled.
- A separate headless GNOME Shell compositor drove native Wayland resize, minimize, restore and close while the imported arch ran on the Intel GPU. The window operations completed and the engine exited cleanly.
- An Intel XWayland run resized the imported scene four times, minimized, restored and closed it. Normal and reversed draw-order captures at 960 × 600 matched pixel for pixel.
- Debug CTest passed fixture loading and mesh reuse, the M2 CPU checks, both presentation paths, and rejection checks for an external buffer, required extension, missing normals, invalid topology, singular and negative transforms, empty scene, excessive count and invalid accessor offset.
- Synthetic GLBs exercised multiple primitives, non-indexed geometry, all three index widths, normalized unsigned-byte colours, interleaved positions and matrix nodes. The fixture and rejection tests plus the synthetic cases passed under Clang AddressSanitizer and UndefinedBehaviorSanitizer.
- GCC Debug and Release and Clang Debug builds were exercised. Both SPIR-V stages were validated for Vulkan 1.1. The M2 injected camera control check passed on native Wayland.

Commands from the source root

```sh
python3 tasks/m3_tools/make_arch_fixture.py assets/demo/ruined_arch.glb
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --asset assets/demo/ruined_arch.glb --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json ./build/debug/painter_engine --asset assets/demo/ruined_arch.glb --frames 60
spirv-val --target-env vulkan1.1 build/debug/shaders/scene.vert.spv
spirv-val --target-env vulkan1.1 build/debug/shaders/scene.frag.spv
```

Remaining acceptance work includes numerical assertions for decoded synthetic attributes and transforms, and broader malformed-file coverage. Independent interleaved triangle geometry, malformed indices, non-finite positions, and truncated files have been exercised. Physical input remains unverified. The importer has not been validated against the full range of malformed GLB files and should be treated as experimental until those tests are complete. Windows, Android and alternative GPU configurations remain untested.

## M3 closeout work

The importer now checks accessor alignment before validation, semantic component types, duplicate attributes, quaternion length, finite colour ranges, and affine transform determinants. It computes normal length and triangle area in double precision. Scene expansion is capped at 10,000 draw items and 30,000,000 expanded indices. Imported positions are capped at magnitude 10 billion per component, and hierarchy depth remains 128.

The numerical probe now compares decoded vertex positions, normals, normalized byte and short colours and UVs, index widths, local bounds, material tints, parent-child translation, rotation and nonuniform scale with independently calculated values. A CPU packing check covers offsets for two unique meshes. Rejection coverage includes invalid GLB headers/chunks, buffer and accessor bounds, semantic formats, missing normals, unsupported attributes, non-finite or extreme values, invalid quaternion, duplicate children, cyclic or invalid scene, zero/negative transforms and the instance cap.

Clang ASan/UBSan passed the CPU importer suite and a deterministic 150-case bit-mutation/truncation corpus with seed 19763. The mutation run took 1.71 seconds on this machine. This is bounded test coverage. The native Wayland Intel device presented 120 frames each for the default and arch scenes with synchronization validation and no validation diagnostics. llvmpipe presented 60 arch frames. The arch XWayland resize/minimize/restore and reverse-order captures completed without validation diagnostics and the captures matched. GCC Debug and Release and Clang Debug tests passed. Physical input remains awaiting user verification.

The closeout subsequently added distinct mesh fixtures, normal-matrix assertions and an expanded-index-limit test. Some requested numerical checks and broader malformed-file cases remain outstanding. M4 implementation began before every M3 closeout item had been verified, so the gate was not fully satisfied.

# M4 textures and materials in progress

The current development build uses the installed Fedora libpng 1.6.59 to decode embedded PNG base colour. It maintains separate mesh, image, texture and material identities, a white fallback, sampler settings, and per-material texture descriptors. Base colour factors remain in the per-object push constant. Geometry and texture resources are created at startup and retained through swapchain recreation. The shader passes UVs and multiplies the sampled sRGB texture, linear vertex colour and base-colour factor once, with the existing normal-orientation shading. The renderer requires an sRGB nonlinear swapchain and sRGB image linear-blit support. It rejects unsupported formats instead of switching to an unverified output conversion.

The PNG decoder limits dimensions to 4096 × 4096, encoded bytes to 64 MiB, and aggregate decoded image plus mip payload to 128 MiB. The original texture fixtures and generator are under `assets/demo/m4` and `tasks/m4_tools`. Textures are uploaded to device-local sRGB images and generate their mip chains with linear Vulkan blits. The implementation supports nearest and linear sampling, mip filtering, repeat, mirrored repeat and clamp. Other material textures and extensions, external images, texture transforms, alpha blending and double-sided materials are rejected.

![UV diagnostic on Intel Iris Xe](evidence/m4-uv-iris-xe.png)

![Stone diagnostic on Intel Iris Xe](evidence/m4-stipple-iris-xe.png)

## Observed checks

- Native Wayland Intel Iris Xe presented 120 frames each for the default scene, original arch, UV chart and stone texture with synchronization validation enabled and no Vulkan validation warnings or errors. The Mesa llvmpipe software driver presented 60 textured frames.
- XWayland resize, minimize, restore and close ran with both textures and no Vulkan validation diagnostics. A headless native Wayland compositor also exercised resize, minimize, restore and close with the stone asset.
- Normal and reverse draw-order captures differed by 403 pixels for the UV chart and 401 for the stone chart, in the arch region. The arch contains overlapping blocks. The exact cause is not yet verified.
- CPU tests checked PNG dimensions and two pixel values, image and texture deduplication, a distinct sampler, invalid IDs, and rejection of truncated PNG, external image, JPEG, missing UV, unsupported UV set, invalid sampler and alpha blending.
- GCC Debug, GCC Release and Clang Debug builds passed their available CTest suites. Clang ASan/UBSan passed the CPU M3 and initial material tests. Both scene shaders passed SPIR-V validation for Vulkan 1.1.

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --asset assets/demo/m4/arch_uv_test.glb --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --frames 120
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json ./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --frames 60
```

## Outstanding

M4 acceptance is incomplete. Deterministic GPU pixel/readback tests have not established UV orientation, channel order, exact sRGB conversion, factor multiplication, wrap/filter behavior or mip filtering. Odd-sized mip chains and several image-budget and failure paths need targeted checks. The arch draw-order difference needs an isolated depth test. Physical keyboard and mouse testing remains pending. The previous M3 closeout still has outstanding coverage noted above. Windows, Android, alternate drivers and split queues remain untested.

# M4-R recovery

The recovery added production-path offscreen GPU readback for texture and depth controls, expanded importer numerical and rejection tests, and texture lifetime counters. Intel and llvmpipe passed the implemented pixel checks. The original arch's changed pixels coincide with coplanar block intersections in a CPU projection, and a staggered variant reduced the difference to one pixel. Per-block GPU confirmation remains pending.

**M3 automated acceptance and M4-R remain incomplete.** See [M4R_REPORT.md](M4R_REPORT.md) for exact results, commands and outstanding checks. The user reported that physical controls have not been tested.

# M4-R final closeout and physical input

The user reported on 6 December 2026 that all 11 physical input and window-lifecycle checks passed for the tested build, including capture, movement, mouse look, elevation, speed, Escape release/exit, focus switching, resize and minimize/restore. This is user-reported physical testing, separate from SDL event injection. The supplied pre-closeout Debug baseline reported 13/13 tests passing. See [manual results](../tasks/M4R_MANUAL_RESULTS.md) and [baseline handoff](../tasks/M4R_BASELINE_HANDOFF.md).

Final recovery results are recorded in [M4R_FINAL_REPORT.md](M4R_FINAL_REPORT.md). Input behavior was not intentionally changed during final closeout. The final GCC Debug, GCC Release and Clang Debug suites passed 18/18; Clang ASan/UBSan CPU tests passed 12/12. The GPU arch differences were traced to equal-depth ties. Intel and llvmpipe readback and presentation were exercised with Vulkan validation. **The specified M4-R recovery checks passed.** Partial staging-buffer failures and the XWayland lifecycle texture counters are now tested. M5 has not started. The earlier pending-input statements above are historical and superseded by the user-reported 11/11 results in this section.

# M5 lighting in progress

M5A adds frame-local directional and ambient lighting with numerical CPU/GPU tests; Debug, Release and Clang pass 20/20 tests and sanitizer CPU checks pass 13/13. Singular programmatic transforms and zero-normal handling still require explicit production-path acceptance. M5B shadows, depth evidence and timing are not implemented. M5 is incomplete and M6 has not started. The user-reported M4-R physical controls remain baseline results only. See [M5_REPORT.md](M5_REPORT.md).

## M5 continuation

M5A continuation checks pass: invalid programmatic normals and unsafe models are rejected before GPU recording, and degenerate interpolated normals have tested lit and legacy fallbacks. Current Debug, Release and Clang suites pass 22/22; the selected sanitizer CPU suite passes 14/14. M5B has only sampled-depth capability detection and separately tested frame-local depth storage; there is no shadow pass or shadow mode. M5 remains incomplete; M6 has not started. See [M5_REPORT.md](M5_REPORT.md) for results and limitations.

## M5 directional lighting and shadows — current status

The specified Linux M5 tests passed. Hard directional shadows use per-frame sampled depth and a fitted local light projection; the original M5A and M4-R tests remain in the 25/25 final Debug, Release and Clang suites. The CPU sanitizer suite passed 15/15. Intel and llvmpipe production-path colour/depth readback, 19 resource failpoints and shadow presentation passed; native Wayland and XWayland lifecycle checks completed. Optional PCF, D16 fallback, Windows, Android, split queues, other GPUs and device loss remain untested. M6 has not started. See [M5_REPORT.md](M5_REPORT.md) for timings, screenshots, exact evidence and bias limits. Earlier M5 incomplete statements are historical and superseded by this section.

## M6 experimental painterly rendering — current status

M6 adds object-local two-scale procedural surface marks, footprint fading, independent neutral/stone/foliage/wood draw profiles, an art lab and standard/painterly comparisons. Existing legacy, lit and shadow paths remain available. Final verification, actual captures, performance and limitations are recorded in [M6_REPORT.md](M6_REPORT.md). M7 has not started.

**M6 gate: INCOMPLETE for final visual acceptance.** Recorded-frame and numerical checks pass, but continuous interactive inspection for flicker/crawling is pending. The measured painterly GPU medians exceed the advisory 2× target (about 6.39× lit and 2.93× shadow in this short matched Release test); see [M6_REPORT.md](M6_REPORT.md) for the exact data, images and limitations. No M7 work has begun.


## M6 refinement — current status

The original arch assets and standard/painterly rendering paths remain intact. An optional `--art hybrid` candidate retains the baked stone appearance and applies bounded surface-local foliage and wood modulation. Final GCC Debug/Release and Clang Debug passed 28/28; CPU ASan/UBSan passed 16/16. Intel and llvmpipe hybrid readback and presentation, and both Wayland lifecycle paths, were exercised. The hybrid is faster than the original procedural path on the measured Intel lab, but foliage/wood still need visual improvement and continuous human review; M6 visual acceptance remains pending. The XWayland forward/reverse lifecycle screenshots differ in 403 pixels, in the same region reported by the earlier M6 lifecycle, despite the distinct-depth numerical test passing. See [M6_REFINE_REPORT.md](M6_REFINE_REPORT.md) for exact evidence and limitations. No M7 work has begun.


## M7A stone courtyard — current status

The user confirmed the existing stone direction and reported no motion artifacts during near/far review. The stone-only M6 gate passed after current GPU and mask checks; full M6 visual acceptance, foliage and wood remain pending. The original deterministic six-type stone kit and courtyard use the existing importer and standard shadow renderer. Final compiler suites passed 30/30 and CPU sanitizers 17/17; Intel and llvmpipe presentation and draw-order checks were exercised. The generated scene itself awaits user visual review, and its regular construction and texture repetition remain limitations. See [M7A_REPORT.md](M7A_REPORT.md). M7B, M8 and gameplay have not begun.


## M7B material and vegetation research — incomplete visual review

Research-only CC0 rock/bark controls and an opaque-geometry overgrown scene have been generated locally; the original M7A stone assets are unchanged. All original tests are retained. M7B visual acceptance is pending, as are the restricted alpha-mask/double-sided path, numerical foliage-shadow verification, and a number of visual comparisons; see [M7B_REPORT.md](M7B_REPORT.md). The third-party materials and derivatives are not approved for shipping. No M8 or gameplay work has begun.

## M7B cutout continuation

Checkpoint A remains **incomplete**. An original asymmetric RGBA cutout fixture and importer rejection checks are available, but production MASK and double-sided rendering and matching alpha-tested shadows have not been implemented or GPU-verified. Checkpoint B and M8 have not started. See [M7B_MASK_REPORT.md](M7B_MASK_REPORT.md).

## M7B MASK A1 — standard lit color and depth

The feature branch implements restricted single-sided glTF MASK with material alpha and cutoff in the standard lit color/depth path. Legacy, shadow, painterly, hybrid, BLEND, double-sided and non-unit vertex alpha remain rejected. Color/depth evidence on Intel and llvmpipe and the tested scope are in [M7B_MASK_REPORT.md](M7B_MASK_REPORT.md). A2 cutout shadows, A3 double-sided and artistic modes, checkpoint B and M8 have not started.

## M7B MASK A2/A3 continuation

Single-sided cutout shadows and double-sided MASK/opaque coverage across existing renderer modes are implemented. Controlled shadow-depth and color readbacks passed on Intel and llvmpipe, and the final compiler suites passed 35/35 with 19/19 CPU sanitizer cases. Controlled A2/A3 technical checks pass for the tested Linux scope. A MASK-aware GPU investigation attributed all eight observed Intel lifecycle differences to exact equal-depth arch overlaps; llvmpipe differences at the sampled points were ties as well. This is not a claim for all devices or scenes. Ordinary alpha mipmaps did not preserve coverage in the exercised minification test. Full visual acceptance and the foliage atlas/lab remain open; M8 has not started. See [M7B_MASK_REPORT.md](M7B_MASK_REPORT.md).

## M8A bounded environment — experimental, acceptance incomplete

M8A adds deterministic terrain composed from the committed v6 courtyard, a bounded grove, opt-in analytic daylight and distance fog, and an explicit local shadow-fit experiment. The legacy modes and original assets remain available, and full-scene shadow fitting remains the default. Intel and llvmpipe production rendering, numerical atmosphere/shadow controls and the reported Linux lifecycle paths were exercised. Human visual and current-build physical input review remain pending; the finite terrain edge, repeated vegetation, hard shadows and incomplete coverage listed in [M8A_REPORT.md](M8A_REPORT.md) remain open. No M8B work has begun.
