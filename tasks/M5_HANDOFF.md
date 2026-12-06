# PainterEngine — M5 handoff

## M4-R accepted. Moving to M5.

Reviewed the uploaded `PainterEngine-Starter(4).zip`, final recovery report, source files, test logs and GPU depth evidence. Independently recomputed the final manifest hash (`2132704f41e4e8382d7b21131d6b455c5dbd5321c759f3b0372274ceff0391ee`) and verified all 60 listed file hashes against the archive: 60/60 matched. This validates the consistency of the supplied snapshot, not independent execution.

| Check | Result |
|---|---|
| GCC Debug | 18/18 |
| GCC Release | 18/18 |
| Clang Debug | 18/18 |
| ASan/UBSan CPU | 12/12 |
| Physical controls (user reported) | 11/11 |
| Source checksum matches | 60/60 |

| Intel scene | Changed pixels | Equal-depth ties |
|---|---:|---:|
| UV arch | 403 | 403 |
| Stippled arch | 401 | 401 |
| Staggered arch | 1 | 1 |
| Separated-depth control | 0 | 0 |

The production depth comparison remains LESS. M4-R is closed for the specified acceptance criteria, not universal driver compatibility or exhaustive importer security.

## Roadmap

| Milestone | Status |
|---|---|
| M0 Native engine bootstrap | Complete |
| M1 Vulkan renderer | Complete |
| M2 3D rendering foundation | Complete |
| M3 Mesh and asset pipeline | Complete |
| M4 Textures and materials | Complete |
| M5 Lighting and shadows | Next |
| M6 Custom painterly renderer | Planned |
| M7 Procedural asset engine | Planned |
| M8 Environmental rendering | Planned |
| M9 Native world editor | Planned |
| M10 Open-world streaming | Planned |
| M11 Gameplay integration | Planned |
| M12 Mobile portability | Planned |

## Why M5

The current `scene.frag` uses a fixed orientation cue, `0.58 + 0.40 * facing`, not an actual configurable lighting system. M5 gives us warm direct sunlight, cool ambient fill and cast shadows without changing texture assets. These are building blocks for chromatic shadows and painterly lighting in M6, not the final art style.

| Stage | Scope |
|---|---|
| M5A | Configurable directional diffuse light and ambient colour, linear light, normal correctness |
| M5B | One orthographic directional shadow map, hard shadows, optional 3x3 PCF |

Use a deliberately small original scene: ground, cube/blocker, sphere, colored materials, and separate receiver. Also test existing textured arches. Preserve legacy as the default for regression compatibility, add explicit lit and shadow modes. Native Vulkan 1.1, C++20, SDL3, existing dependencies. No PBR, cascaded shadows, ray tracing, gameplay or painterly renderer yet.

## Rendering architecture

```text
Scene meshes + materials + light configuration
        |                          |
        v                          v
Light-space depth pass       Camera and frame uniforms
        |                          |
   Shadow depth map                |
        |                          |
        +------> Main colour pass <+
                 base texture x lighting
                          |
                     sRGB output
```

Use one shadow map per existing frame slot (two), outside swapchain lifetime; wait frame fence, write depth then sample it with correct Vulkan barriers. Check sampled-depth support separately from normal depth attachment support. Begin at 1024x1024, offer 512/2048 if supported. No mandatory hardware linear depth filtering; nearest/manual comparison. Ambient remains visible in cast shadows. If shadow capability absent, legacy/lit remain available and explicit shadow request reports an error. See official Vulkan synchronization and format documentation (links below).

### Numerical lighting example (white surface; illustrative, not measured)

`outLinear = baseLinear * (ambientRGB + directRGB * max(dot(N,L),0) * visibility)`

For ambient (0.1,0.2,0.3) and direct (0.6,0.4,0.2) at a front-facing point, the ideal SDR sRGB output is approximately:

| Surface | Linear RGB | Encoded 8-bit sRGB |
|---|---|---|
| Directly lit | (0.7,0.6,0.5) | (218,203,188) |
| Fully shadowed | (0.1,0.2,0.3) | (89,124,149) |

This is how a shadow can retain cool colour rather than just becoming black. Actual defaults can differ; test the specified numbers independently. Correct colour conversion occurs once. The values are theoretical, not engine results.

## Commands to execute now

No new packages required upfront. In your existing project, preserve the verified state before changes. The archive report says Git was absent; if present locally, inspect status and preserve any user work. If absent, optionally initialize Git manually after reviewing `.gitignore` and excluding build outputs, private references and generated logs. Do not let Codex reset or clean the project.

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
sha256sum -c docs/evidence/m4r-final/source-final.sha256
unzip -n ~/Downloads/PainterEngine-M5-Codex.zip
cmake --build build/debug
set -o pipefail
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure \
  2>&1 | tee /tmp/painter-m5-baseline.log
```

If the manifest or baseline tests fail, investigate rather than blindly proceeding. If both pass:

```bash
codex "$(cat tasks/M5.md)"
```

If Codex is already open, instruct it: Read tasks/M5.md and tasks/M5_HANDOFF.md. Complete M5A first, then M5B only after M5A passes. Preserve all M4-R regression checks. Report real results in docs/M5_REPORT.md using the template and stop before M6.

## After implementation (prospective CLI)

```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure
./build/debug/painter_engine --scene lighting --lighting lit
./build/debug/painter_engine --scene lighting --lighting shadow --shadow-size 1024
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow
cat docs/M5_REPORT.md
```

These new CLI options do not exist in the supplied M4-R code. They are the M5 implementation contract. Use existing default/legacy scene for comparison. Send the report and updated source archive for the next review.

## Acceptance and stop conditions

| Requirement | Expected |
|---|---|
| Prior regression | All 18 existing tests still pass |
| Lighting | Independent CPU/GPU numerical checks including transformed normals and textured materials |
| Shadow correctness | Known lit/occluded pixels, ambient retained, moved light/blocker, distinct-depth order independence |
| Resource lifetime | Frame-local shadow resources, correct transitions, failure cleanup, resize and shutdown |
| Validation | No warnings/errors for exercised GPU paths |
| Builds | GCC Debug/Release, Clang Debug, ASan/UBSan CPU, production build and all SPIR-V modules |
| Hardware | Intel 120-frame runs, llvmpipe 60-frame shadow run where supported |
| Evidence | Actual screenshots and shadow depth evidence, timing and memory accounting |

Do not start M6 until all mandatory M5 criteria pass. PCF is optional. No guaranteed frame-rate target; record comparable timings and support status. The next milestone is M6: stable object-space stippling, broken-colour shading and material-specific painterly rendering.

## Sources and limitations

Archive report and logs: `docs/M4R_FINAL_REPORT.md`, `docs/evidence/m4r-final/`, source manifest. Relevant implementation: `src/render/Renderer.*`, `Swapchain.*`, `Pipeline.*`, `Depth.*`, `shaders/scene.*`, `tests/gpu_readback.cpp`.

- https://docs.vulkan.org/spec/latest/chapters/formats.html
- https://docs.vulkan.org/guide/latest/synchronization_examples.html
- https://docs.vulkan.org/spec/latest/chapters/textures.html

Reviewed source and logs, independently checked 60 file hashes; did not compile or rerun Vulkan/sanitizer tests. Windows, Android, split graphics/present queues and other GPU families remain untested. Proposed M5A/M5B split, lighting model, shadow resolution, explicit mode interface and optional PCF are engineering decisions, not preexisting functionality. ZIP contains instructions only; it does not modify the existing engine.
