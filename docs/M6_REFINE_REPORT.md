# M6 refinement: results and remaining acceptance

**Status: experimental; continuous visual acceptance pending.** The ancient stone assets and both original rendering paths are preserved. The original arch's standard and hybrid still captures are pixel-identical at 1280×720. Use the standard baked path as the stone baseline; the hybrid adds no stone marks. The candidate improves measured cost over the existing procedural path, but the foliage looks subtle and smooth in the mid-distance capture and the wood grain is difficult to assess at the lab's scale. Improvement and artistic acceptance for these materials are **not established**. No M7 work has begun.

## Material comparison and decision

- **Baked:** the unmodified original 128×128 RGBA stippled arch texture, mipmapped and rendered with `--art standard`; the user approved this stone direction. The visual appearance is substantially baked into the existing texture, not evidence of procedural shader quality.
- **Procedural reference:** `--art painterly`, the original two-scale M6 shaders with coarse and fine object-local hash work. Their many hashes and push constants are plausible overhead sources, not an isolated profiling result.
- **Hybrid candidate:** `--art hybrid`, same texture sampling, material and lighting/shadow architecture. Stone and neutral return the sampled colour unchanged. Foliage uses one integer cell hash and two unequal overlapping ellipsoids plus a smooth grouping signal; wood uses coherent local directional waves. Derivative-based distance fade reduces fine variation. No screen-space filter, runtime texture upload, new asset, descriptor or material texture is introduced. Presets, seeds, object-local coordinates and 112-byte total push constants reuse M6 infrastructure. This is a baked-base plus procedural-modulation hybrid; the lab's white fallback texture does not contain baked brush detail. It is not a demonstrated replacement for the original procedural mode.

One initial candidate and one filtering correction were tested. Initially the near/far red deviation standard deviations were 3.38604 and 2.85558, failing the requirement that far be below 80% of near. The correction tightened the fade, yielding 3.04125 and 0.686623, with far mean −1.52778 bytes in the controlled test. The initial failure is preserved in [the log](evidence/m6-refine/hybrid-filter-initial-failure.log). The stronger fade may contribute to weak mid-distance material detail; no further optimization iteration was attempted.

Matched actual XWayland captures use 1280×720, identical geometry, camera, lighting and shadow settings for each set: [arch standard](evidence/m6-refine/arch-standard.png), [arch procedural](evidence/m6-refine/arch-painterly.png), [arch hybrid](evidence/m6-refine/arch-hybrid.png); [lab mid standard](evidence/m6-refine/lab-mid-standard.png), [lab mid procedural](evidence/m6-refine/lab-mid-painterly.png), [lab mid hybrid](evidence/m6-refine/lab-mid-hybrid.png). Close, far, grazing and untextured profile captures are in [the evidence directory](evidence/m6-refine/). These stills do not verify temporal stability. Primitive foliage silhouette is a geometry limitation.

## GPU timings

Intel Iris Xe, native Wayland, Release, FIFO, 1600×900, fixed mid lab camera or original arch, 1024 shadow map where applicable. Each of three interleaved runs used 150 frames: 30 warmup, 120 GPU timestamp samples. Entries are median / p95 milliseconds; last column is median of the three medians. Timestamp valid bits 36 and period 52.0833 ns. No other test GPU workload was intentionally run during the final benchmark sequence. CPU timing was not implemented. These are not FPS or large-world predictions. Raw logs and reproducible commands are in `docs/evidence/m6-refine/final-*.log` and `tests/m6r_benchmark.py`.

| Scene | Path | Run 1 median / p95 | Run 2 median / p95 | Run 3 median / p95 | Median of medians |
|---|---|---:|---:|---:|---:|
| lab-lit | standard | 0.171562 / 0.200937 | 0.185104 / 0.222448 | 0.159792 / 0.184479 | 0.171562 |
| lab-lit | painterly | 0.641562 / 0.980677 | 0.977552 / 1.231460 | 0.977969 / 1.219790 | 0.977552 |
| lab-lit | hybrid | 0.370521 / 0.400833 | 0.364531 / 0.449271 | 0.327396 / 0.425833 | 0.364531 |
| lab-shadow | standard | 0.414062 / 0.455521 | 0.406458 / 0.520729 | 0.435937 / 0.576458 | 0.414062 |
| lab-shadow | painterly | 1.035260 / 1.253910 | 0.978281 / 1.182810 | 1.348800 / 1.466670 | 1.035260 |
| lab-shadow | hybrid | 0.643385 / 0.691406 | 0.617552 / 0.652135 | 0.545365 / 0.672865 | 0.617552 |
| arch-shadow | standard | 0.171667 / 0.189531 | 0.187292 / 0.210417 | 0.162656 / 0.186927 | 0.171667 |
| arch-shadow | painterly | 0.265677 / 0.307812 | 0.307135 / 0.348229 | 0.306719 / 0.331562 | 0.306719 |
| arch-shadow | hybrid | 0.181458 / 0.216458 | 0.202448 / 0.220781 | 0.206927 / 0.229323 | 0.202448 |

Hybrid versus standard is 2.12× lit (+0.192969 ms), 1.49× shadow (+0.203490 ms), and 1.18× on the baked arch shadow (+0.030781 ms). Original procedural versus standard is 5.70× lit and 2.50× shadow. Hybrid reduces the incremental cost relative to original procedural by about 76% lit and 67% shadow, calculated from median-of-medians differences. The 2× target is advisory; lit remains slightly above it. Runs vary and one GPU/scene cannot establish general performance. Earlier baseline runs, performed before the candidate, are preserved as `baseline-*.log`; their median-of-medians standard/procedural were 0.280052/1.638700 ms lit, 0.558177/1.958750 ms shadow, and 0.240052/0.520000 ms arch shadow.

## Verification and limitations

| Check | Result and evidence |
|---|---|
| Original hashes and baseline | PASS: supplied M6 manifest verified before edits; [stone hashes](evidence/m6-refine/stone-before.sha256) still match. GCC Debug baseline 27/27. Rollback snapshot: `../PainterEngine-M6Refine-Baseline.zip`, SHA-256 `86a61ba0d7e1d609902cb219fcd412f274f6b6494f009456c43963bfd707c233`. |
| Final regression | PASS: GCC Debug [28/28](evidence/m6-refine/gcc-debug.log), GCC Release [28/28](evidence/m6-refine/gcc-release.log), Clang Debug [28/28](evidence/m6-refine/clang-debug.log); 16/16 CPU [ASan/UBSan](evidence/m6-refine/sanitizers.log). Existing 27 tests retained. `BUILD_TESTING=OFF` built; 10 SPIR-V files present in Debug shader directory passed `spirv-val --target-env vulkan1.1`. |
| Hybrid readback | PASS for specified samples on [Intel](evidence/m6-refine/intel-hybrid-gpu.log) and [llvmpipe](evidence/m6-refine/llvmpipe-hybrid-gpu.log): neutral and textured stone within 3 bytes of standard; deterministic repeats; seed changed 74/256 red samples; compensated rigid transform maximum difference 0; distinct foliage/wood profiles; near/far filtering result above. Nonuniform transform, degenerate normals and large coordinates exercised. This includes opaque output and the existing sRGB texture sample; it does not prove every texture profile or seam. |
| Shadow and failures | PASS for tested production pipelines: hybrid shadow pixel RGB `(86,123,147)`, unblocked red 211 on Intel; reversed distinct-depth draw produces identical offscreen output. A missing hybrid shader is rejected and a valid pipeline remains usable. Existing invalid-profile, resource failures, mip, texture sRGB and sampler tests passed in the full suite. Those retained tests do not exhaustively test every hybrid UV seam, tiling frequency, alpha input or device-loss path. |
| Presentation | PASS for tested paths with synchronization validation and no Vulkan validation diagnostics: Intel 120 frames each lab lit/shadow and textured shadow arch; llvmpipe 60 shadow frames. [Intel lit](evidence/m6-refine/intel-hybrid-lit.log), [shadow](evidence/m6-refine/intel-hybrid-shadow.log), [arch](evidence/m6-refine/intel-arch-hybrid.log), [llvmpipe](evidence/m6-refine/llvmpipe-present.log). |
| Lifecycle | PASS for automated resize/minimize/restore/close on [native Wayland](evidence/m6-refine/native-lifecycle.log) and [XWayland](evidence/m6-refine/xwayland-lifecycle.log); uploads/descriptors stayed 2/2/2. The native compositor emitted unrelated desktop-service warnings. XWayland forward/reverse screenshots differed in 403 pixels, bbox `(379,170,579,281)`, maximum channel delta 136; the earlier M6 lifecycle recorded the same bbox. Cause is not established by this experiment, and those screenshots do not prove pixel-identical draw order. |
| Human and temporal review | **PENDING**. The user liked the original stone direction only. A reproducible 300-frame hybrid sweep [ran](evidence/m6-refine/hybrid-sweep.log), but it was not continuously inspected by a human. Stills and numerical sampling cannot establish absence of shimmer, seams or popping. |

The arch texture has eight mip levels, 87,380 logical RGBA bytes for the full chain; actual device allocation may include alignment and was not separately measured. The candidate adds zero texture storage and no uploads, descriptor allocations or updates per frame. The same one colour texture sample is used; shadow mode additionally uses the existing shadow sampling. Vulkan sRGB sampling and the existing sRGB output path are reused; no scalar texture is introduced. Output remains opaque as in the existing engine. Actual Intel 1024 shadow resources total 9,469,952 allocation bytes for two frame slots in the capture log. The candidate preserves the existing sampler and mip behavior; repeated UVs and profile metadata are tested by the retained standard-path suite, not exhaustively revalidated for every hybrid surface.

Source manifest: [source-final.sha256](evidence/m6-refine/source-final.sha256), manifest SHA-256 `613ebedee0f41ebfe1451424116b11214ad39bbd0d28fefda516146b7941d104`; [verification](evidence/m6-refine/source-final-verify.log). Shader/texture and tests are included. Other devices, D16 fallback, split queues, Windows, Android, dense vegetation and large environments remain untested. No packages were installed.

## Commands and review

Run from the engine root (each command opens a window):

```sh
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art standard
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art painterly --art-profile stone
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --art hybrid --art-profile stone
./build/debug/painter_engine --scene art --lighting shadow --art hybrid --art-view close
./build/debug/painter_engine --scene art --lighting shadow --art hybrid --art-sweep --frames 300
python3 tests/m6r_benchmark.py
```

Review foliage and wood at close, mid, far and grazing views; move continuously and inspect crawling, flicker, cell seams, repeated marks, popping and attachment. Compare against `--art painterly` and `--art standard` with the same view. Report observations before treating M6 visual acceptance as complete.
