# Painter Engine

Android is now the primary product target; the Linux desktop remains a supported development and regression platform. The first Android Vulkan build is experimental and uses the same renderer as Linux. See [M8B report](docs/M8B_REPORT.md) for the tested device, measurements and outstanding lifecycle and visual checks.

Painter Engine renders an original 3D scene with a ground plane, cubes and a sphere in a resizable SDL3 window. It uses indexed geometry, a depth buffer and a free-flight camera. The Linux builds have run on Intel Iris Xe hardware and the Mesa llvmpipe software driver. [Test results and captured frame](docs/STATUS.md)

## Build and run on Linux

Use a C++20 compiler, CMake 3.24 or newer, Ninja, SDL3, GLM and libpng development files, a Vulkan loader and development headers with the `VK_EXT_swapchain_maintenance1` declarations, and glslang (`glslangValidator` or `glslang`). Running the application requires a graphical desktop and a Vulkan 1.1 implementation with swapchain support. Debug builds also require the Khronos validation layer and debug utils.

From the directory containing this README, run

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
./build/debug/painter_engine
```

Click inside the window to capture the mouse. Move with W, A, S and D, rise with Space, descend with Ctrl and hold Shift for faster movement. Move the mouse to look around. Escape releases mouse capture, and Escape again or the window close button exits. Resize, minimize and restore are supported. The startup log identifies the SDL video driver, selected Vulkan device, graphics and presentation queue families, and swapchain pixel dimensions.

CMake compiles the two GLSL stages to SPIR-V when their sources change. Keep the generated `shaders/` directory next to the executable when moving a build. Shader loading works from other working directories.

## Test

```sh
VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug -V
```

CTest runs CPU importer checks, an offscreen Vulkan readback diagnostic, and display smoke tests that submit and present 60 frames before teardown. A frame shortfall, initialization failure, or Debug validation error fails the test. GPU tests require a display and Vulkan device. The offscreen diagnostic checks validation warnings and errors through teardown. To choose a different frame count, run `./build/debug/painter_engine --frames 120`.

To load the included original GLB fixture or texture diagnostics, run

```sh
./build/debug/painter_engine --asset assets/demo/ruined_arch.glb
./build/debug/painter_engine --asset assets/demo/m4/arch_uv_test.glb
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb
```

Explicit asset paths are resolved from the caller's working directory. The importer currently accepts a restricted static GLB subset described in [status](docs/STATUS.md#m4-textures-and-materials-in-progress).

Recovery results and remaining acceptance checks are in [M4R_FINAL_REPORT.md](docs/M4R_FINAL_REPORT.md); the prior [M4R report](docs/M4R_REPORT.md) is preserved. Base-colour PNGs must be untagged or sRGB (compatible sRGB gamma/chromaticity metadata is accepted); embedded ICC and other unsupported colour profiles are rejected, not converted.

For a Release build, use

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release
./build/release/painter_engine
```

## Source map

| Location | Responsibility |
| --- | --- |
| `src/platform/Window.*` | SDL video lifetime, window events, drawable pixel size, Vulkan surface creation |
| `src/render/Device.*` | Instance, validation callback, physical/logical devices and queue selection |
| `src/render/Swapchain.*` | Surface negotiation, per-image views, framebuffers and presentation synchronization |
| `src/render/Pipeline.*` | SPIR-V loading, render pass, graphics pipeline and draw recording |
| `src/render/Renderer.*` | Frame slots, command pool, acquisition, submission and swapchain recreation |
| `src/scene/` | Mesh generation, scene instances and camera math |
| `src/render/Buffer.*`, `Depth.*`, `MeshBuffers.*` | GPU memory, depth images and indexed geometry uploads |
| `src/main.cpp` | Application lifetime, bounded smoke run and exit status |
| `shaders/` | Original vertex and fragment sources |

The project vision and milestone sequence live in [VISION.md](docs/VISION.md) and [MILESTONES.md](docs/MILESTONES.md). Keep the private reference videos outside the distribution. M2 uses generated geometry and vertex colours. See [M2 results](docs/STATUS.md#m2-native-3d-foundation) for verification and limitations.

## Dependencies and licenses

SDL3, GLM, libpng and the Vulkan loader are system dependencies. libpng uses the libpng license. The test suite also uses Python 3. Vendored cgltf v1.15 is MIT licensed with provenance in `third_party/cgltf/README.md`. GLM is MIT licensed. SDL uses the zlib license for its core, and the Vulkan headers and loader use Apache-2.0. CMake (BSD-3-Clause core), Ninja (Apache-2.0) and glslang (mixed licenses) are build tools. The debug layer and optional SPIRV-Tools verifier use Apache-2.0 for their core. Distribution packages include additional component notices. The Fedora package license identifiers for this machine are recorded in [STATUS.md](docs/STATUS.md#licenses).

M5 provides linear directional and ambient light and hard directional shadows. Legacy remains the default. Run `./build/debug/painter_engine --scene lighting --lighting shadow --shadow-size 1024` or use `--lighting lit`; shadow sizes 512, 1024 and 2048 are supported when the device supports sampled depth. Use `--benchmark --frames 150` to report GPU timestamps after 30 warmup frames. See the [M5 report](docs/M5_REPORT.md) for tests and limitations.

M6 adds an experimental object-local painterly mode alongside the default standard renderer:

```sh
./build/debug/painter_engine --scene art --lighting shadow --art painterly --art-view mid
./build/debug/painter_engine --scene art --lighting shadow --art standard --art-view mid
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art painterly --art-profile stone
./build/debug/painter_engine --scene art --lighting shadow --art painterly --art-sweep --frames 300
```

`--art-view` accepts `close`, `mid`, `far` or `grazing` for the art lab. `--art-profile` applies `neutral`, `stone`, `foliage` or `wood` to imported assets and requires painterly or hybrid mode. Both modes require `--lighting lit` or `--lighting shadow`; legacy plus painterly is rejected. Marks use mesh-local coordinates, so translation and rotation carry them with the object; object scaling stretches them. See [M6 report](docs/M6_REPORT.md) for comparisons, GPU costs and visual limitations.


M6 refinement adds an **experimental** hybrid mode. It retains the existing mipmapped base texture, leaves stone and neutral profiles unchanged, and applies a cheaper object-local modulation for foliage and wood. The original standard and painterly modes remain available.

```sh
./build/debug/painter_engine --scene art --lighting shadow --art hybrid --art-view mid
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art hybrid --art-profile stone
./build/debug/painter_engine --scene art --lighting shadow --art hybrid --art-sweep --frames 300
```

See [M6 refinement results](docs/M6_REFINE_REPORT.md). Continuous interactive visual review remains pending.


## M7A stone courtyard

The original offline stone kit and courtyard are generated deterministically using Python's standard library and the unchanged M4 stone texture:

```sh
python3 tools/assets/generate_m7a.py --seed 714
./build/debug/painter_engine --asset assets/demo/m7a/ruined_courtyard.glb --lighting shadow --art standard
./build/debug/painter_engine --asset assets/demo/m7a/ruined_courtyard.glb --lighting shadow --art standard --courtyard-view overview
```

`--courtyard-view` selects `overview`, `close`, or `grazing` fixed starting views for imported assets; normal camera controls remain available in interactive runs. The generator refuses to replace a different file; use `--output` to generate alternative seeds in a separate directory. Byte reproducibility is verified using the recorded Python version. See the [M7A report](docs/M7A_REPORT.md) for measurements, screenshots and limitations.


## M7B research controls

M7B experiments use the CC0 research inputs in `research/m7b/inputs/` and Pillow/NumPy offline. The inputs, derived controls and evidence are included for reproducibility; they are research-only and are not approved as original shipping assets. See [M7B report](docs/M7B_REPORT.md) and [provenance](docs/M7B_PROVENANCE.md) for commands, results, status and limitations. The later MASK checkpoint adds restricted glTF MASK and double-sided support; see the next section for its tested scope.

## M7B MASK A2/A3 (experimental)

glTF `MASK` and double-sided materials are supported in the legacy, lit, shadow, painterly and hybrid modes; cutout shadow casting uses the same alpha cutoff. glTF `BLEND` and non-unit vertex alpha remain unsupported. The overlapping diagnostic arch contains equal-depth surfaces, so its draw order can change tie pixels; the controlled distinct-depth checks pass. Generate the original diagnostic fixture after configuring tests and run:

```sh
cmake --build build/debug
./build/debug/painter_engine --asset build/debug/mask-a1.glb --lighting lit --art standard
```

See [MASK report](docs/M7B_MASK_REPORT.md) for numerical evidence and scope. Alpha-coverage-preserving mipmaps and artistic review remain unverified.

## M7B foliage experiment

Original experimental tree, vine and courtyard assets can be regenerated without network inputs using Python and Pillow:

```sh
python3 tools/assets/generate_m7b_foliage.py
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v3/tree.glb --lighting shadow --art standard --foliage-view mid
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v3/courtyard.glb --lighting shadow --art standard --courtyard-view close
```

The generator refuses to overwrite differing files. Views `close`, `mid`, `far`, and `grazing` are fixed starting positions; ordinary movement remains available. Assets are experimental and human visual approval is pending. The v3 atlas uses ordinary GPU mips. A later restricted opt-in candidate is described below. See [foliage report](docs/M7B_FOLIAGE_REPORT.md) for evidence and open work.

## M7B foliage refinement (experimental)

Generate the separate v4 plant and original stone experiments using Python, Pillow and NumPy. CC0 stone remains a labeled research comparison only.

```sh
python3 tools/assets/generate_m7b_refined.py
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v4/tree.glb --lighting shadow --art standard --foliage-view mid --foliage-mips coverage
```

`--foliage-mips ordinary` is the default. The opt-in candidate handles compatible MASK images; shared incompatible uses and non-power-of-two dimensions fall back to ordinary mipmaps. See the [refinement report](docs/M7B_FOLIAGE_REFINE_REPORT.md) for restrictions, measurements and pending visual review.

## M7B spatial growth (experimental)

The v5 generator uses deterministic spatially distributed branch graphs and original materials:

```sh
python3 tools/assets/generate_m7b_growth.py
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v5/tree.glb --lighting shadow --art standard --foliage-view mid
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v5/courtyard.glb --lighting shadow --art standard --courtyard-view eye
```

The existing opt-in `--foliage-mips coverage` remains experimental and ordinary mips remain the default. See the [growth report](docs/M7B_GROWTH_REPORT.md) for matched v4/v5 views, GPU motion and shadow tests, costs, and pending visual review.

## M7B v6 foliage and reference (experimental)

The v6 generator produces original test assets without external image inputs:

```sh
python3 tools/assets/generate_m7b_v6.py --output assets/demo/m7b-foliage-v6
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v6/v6-tree.glb --lighting shadow --art standard --foliage-view mid
./build/debug/painter_engine --asset assets/demo/m7b-foliage-v6/v6-courtyard.glb --lighting shadow --art standard --courtyard-view eye
```

The tree selector also supports `front`, `side` and `back` views. Ordinary mips remain the default; the existing `--foliage-mips coverage` option is experimental. See the [v6 report](docs/M7B_V6_REPORT.md) for actual GPU reference comparisons, timings, the lifecycle investigation and pending visual review.

### M8A environmental experiment

The experimental bounded environment is generated from the committed v6 courtyard:

```sh
python3 tools/assets/generate_m8a_terrain.py --courtyard assets/demo/m7b-foliage-v6/v6-courtyard.glb --output /tmp/painter-m8a
./build/debug/painter_engine --asset assets/demo/m8a/valley-courtyard.glb --lighting shadow --art standard --environment daylight --courtyard-view eye
```

`--environment off|daylight` defaults to off; daylight requires lit or shadow lighting. `--fog-density` accepts a finite number from 0 to 1 for daylight; zero retains the sky without fog. `--shadow-fit full|local` defaults to full. The experimental local fit requires shadow mode and the M8A `valley-courtyard.glb`: it fits the static courtyard items while still drawing the terrain in the shadow pass. It may clip outlying casters and receivers and is not suitable for dynamic scene edits. `--courtyard-view overview` offers a diagnostic aerial view. Interactive keyboard and mouse controls remain available when running without `--frames`. See [M8A_REPORT.md](docs/M8A_REPORT.md) for evidence, exact limitations and acceptance status.

## Experimental Android build

The arm64 Android package uses the installed SDK/NDK, host shader compiler and original SDL3 Android Java sources. Provision approved SDL 3.4.22 and libpng 1.6.59 sources in `build/android-deps/`, alongside the system GLM headers, then run:

```sh
export ANDROID_HOME=/path/to/Android/Sdk
export JAVA_HOME=/path/to/jdk
bash scripts/configure-android.sh
bash scripts/package-android.sh
```

The local debug-signed APK is `build/android-package/PainterEngine-mobile-debug.apk`; the native library uses Release settings. The package script uses installed `aapt2`, `d8`, `zipalign` and `apksigner` without downloading dependencies, and creates a local debug key under the ignored build directory. SDL and libpng source URLs and checksums are recorded in the report. Install only on an authorized device. Android uses a left-side movement stick and right-side look gestures. A test launch can select `painter_scene` (`arch`, `tree`, `temple`, `valley`, `pool`), `painter_lighting` (`lit`, `shadow`), `painter_shadow_size` (`512`, `1024`, `2048`), `painter_art` (`standard`, `hybrid`, `painterly`) and `painter_atmosphere` (`off`, `daylight`) as string intent extras. `painter_run=short` renders 360 frames for bounded tests. Interactive valley launches default to first-person exploration with a visible joystick, right-side look and two-finger pinch zoom, RUN, JUMP and RESET. Set `painter_explore=off` to use the historical benchmark controls. The `pool` preset enables an experimental original courtyard with opt-in anime daylight, procedural clouds and opaque rippling water; `painter_effects` accepts `off`, `clouds`, `water` or `all`. The Android renderer rebuilds the GPU session after surface loss while retaining the in-process scene and player state; device loss and process death are not recovered. The [M8B report](docs/M8B_REPORT.md) includes a standalone monitored 15-minute test command and remaining limitations.

To open the M8B pool courtyard on an authorized connected Android device:

```sh
"$ANDROID_HOME/platform-tools/adb" shell am force-stop org.painterengine.mobile
"$ANDROID_HOME/platform-tools/adb" shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene pool --es painter_run interactive --es painter_explore on --es painter_daylight_style anime --es painter_effects all
```

### Experimental M8Q graphics settings

The in-game **SET** button opens Low, Medium, High and Ultra, 30/60 FPS targets and the performance overlay. Low uses 65% internal dimensions and 512 shadows; Medium uses 80% and 512; High and Ultra use native scene resolution and 1024/2048 shadows. Low retains the water fallback and disables clouds and animated water. Other tiers enable supported scene effects. The HUD is drawn at native resolution. Android selections persist in app-private storage. Automatic scaling is unavailable while its acceptance checks remain incomplete.

Desktop options `--quality low|medium|high|ultra`, `--render-scale 50..100`, and `--fps-cap 30|60` are also Android string extras `painter_quality`, `painter_render_scale`, and `painter_fps_cap`. Explicit scale, shadow size and cap override the preset. With no preset or saved interactive preference, historical direct rendering and pacing are used. `--force-composite` is a desktop diagnostic. A capped render-return interval is not the same as display FPS. See the [M8Q report](docs/M8Q_REPORT.md) for device measurements, known limitations and a monitored standalone 15-minute command.

### M8C-R2 experimental material controls

`--art anime` enables a bounded linear-light value remap in the existing lit color pipelines. `--shadow-filter pcf4` enables an optional four-comparison bilinear shadow filter in the standard/anime shadow pipeline; the default remains hard shadows. Both options are experiments, do not replace painterly/hybrid modes, and retain their settings through quality resource recreation. For example:

```bash
./build/debug/painter_engine --asset assets/research/m8c-r2/material-controls/rock-raw.glb --lighting shadow --art anime --shadow-filter pcf4 --courtyard-view eye
```

Offline Blender and material-control tools, visual evidence, measured results and limitations are documented in [M8C_R2_REPORT.md](docs/M8C_R2_REPORT.md). These study assets are research controls, not approved game art.

The M8C-R3 panorama is an opt-in background for the daylight renderer. The
existing analytic sky remains the default. For example:

```bash
./build/debug/painter_engine --asset assets/demo/m8c-r3/hero-corner.glb \
  --courtyard-view eye --lighting shadow --environment daylight \
  --daylight-style anime --water on \
  --sky-panorama assets/research/m8c-r3/panorama.png
```

The input must be a 2:1 PNG (the alpha channel is ignored) at most 2048 pixels wide. The panorama is
sampled as sRGB and supplies background colour only; it does not illuminate
objects. On the debug Android APK, `painter_scene=m8cr3-corner` selects this
experimental scene, and `painter_sky=analytic|painted` selects the sky. Its
third-party input credits and remaining artistic limitations are documented in
[the R3 provenance](assets/research/m8c-r3/PROVENANCE.md) and
[the R3 report](docs/M8C_R3_REPORT.md).

### Experimental jungle lake

The Android debug build defaults to the `jungle-lake` scene. Enter the lake to
see DIVE; use SURF or UP to return to the surface. Swimming and underwater
rendering are early approximations, not full fluid physics. Earlier scenes and
quality settings remain available. See [the R3 report](docs/M8C_R3_REPORT.md).

The separate R4 jungle-lake experiment preserves the previous default scene.
After installing the debug APK, open R4 on a USB-connected phone with:

```bash
"$HOME/Android/Sdk/platform-tools/adb" -d shell am start -n org.painterengine.mobile/.PainterActivity --es painter_scene jungle-r4 --es painter_run interactive --es painter_explore on
```

See [the R4 report](docs/M8C_R4_REPORT.md) for its current results and limitations.

The R4 test scene also accepts `--es painter_water_style clear`, `jade`,
`bright`, or `legacy` and `--es painter_wind calm|breeze|windy` on the Android
launch command. The scene wind changes directional bands, surface shading and
painted colour drift. Character entry, wading and swimming strokes add
strength-scaled rings; the rejected droplets remain disabled. These are
experimental shader effects, not a fluid simulation. Water styles are manual
choices on this scene; automatic biome assignment is future work. See
[the R4 water report](docs/M8C_R4_WATER_REPORT.md) for phone captures, checks
and limitations.
