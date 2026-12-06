# PainterEngine — M5B continuation handoff

## M5A accepted; M5B next
The latest terminal output confirms the M5A acceptance gate passed. The CLI message `Shadow mode is not yet available` is expected: the shadow-map resources exist as standalone resources but are not connected to rendering. It is not a driver or installation failure. Do not restart M5A or begin M6.

## Reported verification
| Check | Result |
|---|---|
| GCC Debug | 22/22 |
| GCC Release | 22/22 |
| Clang Debug | 22/22 |
| ASan/UBSan CPU | 14/14 |
| Latest local Debug run | 6.08 seconds, 0 failures |

The report confirms singular transformations, invalid vertex normals and degenerate interpolated normals are handled and tested through production paths. Source of results: user-supplied terminal output and current M5_REPORT.md continuation, 6 December 2026. No independent execution or latest-source inspection by the planning assistant.

| Component | State |
|---|---|
| Directional and chromatic ambient lighting | Complete |
| Normal validation | Complete |
| Sampled depth format selection | Implemented |
| Frame-local depth images, views, sampler | Standalone implementation |
| Light-space projection, depth pass | Pending |
| Shadow synchronization and sampling | Pending |
| GPU verification, lifecycle, performance | Pending |

Both tested devices report D32_SFLOAT at 512/1024/2048. Two 1024² depth images: raw storage 8,388,608 B (8 MiB); Intel reported 9,469,952 B (9.03 MiB); llvmpipe 8,388,608 B (8 MiB). These are standalone test allocation requirements, not total engine memory or active renderer resource costs. Integration, not reported hardware support, is the remaining issue.

## Next implementation sequence

```text
[Existing ShadowMaps + validated scene geometry]
                       |
          [Fitted light-space projection]
                       |
             [Depth-only shadow pass]
                       |
             [Frame-local depth image]
                       |
              [Write/read barrier]
                       |
        [Main shader: sample shadow depth]
                       |
      [Ambient + visible directional light]
                       |
             [Rendered scene + evidence]
```

1. First visible hard shadow: fit light projection, connect existing resources, record depth pass, transition image and sample in production shader. No PCF until hard shadows work; PCF optional. 
2. Numerical checks: lit/occluded pixels, moved/removed blocker, light direction, outside coverage, bias/self-shadow, camera stability, texture and supported sizes.
3. Final acceptance: lifecycle, resource failure paths, full compiler and sanitizer regression, GPU readback, screenshots, timestamps and memory accounting. Preserve original M5 requirements. Do not stop at allocation alone or start M6.

## Commands now
No additional software installation is required upfront. Run in Bash:

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
sha256sum -c docs/evidence/m5-continue/source-current.sha256
unzip -n ~/Downloads/PainterEngine-M5B-Codex.zip
codex "$(cat tasks/M5B.md)"
```

If checksum mismatches, investigate local changes before launching; never reset merely to match. The user's Debug baseline just passed, so no redundant baseline rerun is necessary unless the source changes. If Codex is open, tell it: `Read tasks/M5B.md and tasks/M5B_HANDOFF.md, then complete the remaining M5B implementation and original M5 acceptance criteria. M5A is accepted. Do not stop at standalone image allocation. Preserve the existing tests and do not start M6.`

## Commands after shadow implementation
```bash
cmake --build build/debug
./build/debug/painter_engine --scene lighting --lighting shadow --shadow-size 1024
./build/debug/painter_engine --asset assets/demo/m4/arch_stipple.glb --lighting shadow --shadow-size 1024
```
These shadow commands are prospective; they will fail until M5B is connected. When successful, inspect the cast shadow and whether camera movement is stable. Then run:

```bash
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
cat docs/M5_REPORT.md
```

Provide the final report and latest source ZIP. M5 is accepted only when all original mandatory acceptance checks pass. The next feature after M5 is M6, our custom painterly renderer.

## Limitations and decisions
This handoff uses the latest pasted report, not an inspection of the latest modified source or an independently reproduced GPU run. The task package contains Markdown only and does not overwrite engine source. The three-stage implementation order and deferral of optional PCF are proposed engineering decisions. Windows, Android, split graphics/present queues and other GPU families remain untested. The previous 11/11 physical controls apply to the M4-R user-reported baseline; M5 physical controls have not been retested. No current performance or shadow rendering success claim.
