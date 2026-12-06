# M4-R final closeout: user-reported baseline and physical input evidence

Date: 2026-12-06 (IST). Evidence supplied by the user; not independently reproduced by the assistant.

## Automated baseline

Command:
```bash
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure \
  2>&1 | tee /tmp/painter-m4r-final-baseline.log
```

Result: 13/13 passed, zero failures, 4.53 seconds total. All named tests passed: glb_rejections, glb_mutation, glb_work_cap, glb_numerical, glb_synthetic, gpu_readback, material_rejections, materials, present_textured, glb_fixture, present_asset, scene_math, present_scene. This is the pre-closeout baseline, not evidence that the remaining final acceptance checks have been implemented.

## Physical input and window lifecycle

| Check | User-reported result |
|---|---|
| Left click: mouse capture | PASS |
| WASD: camera movement | PASS |
| Mouse: camera rotation | PASS |
| Space: upwards | PASS |
| Ctrl: downwards | PASS |
| Shift: faster movement | PASS |
| Esc: release mouse capture | PASS |
| Esc again: exit | PASS |
| Alt+Tab: focus switch and return | PASS |
| Window resize | PASS |
| Minimize/restore | PASS |

All 11 manual checks passed. Update docs/STATUS.md and the final recovery report to record this evidence. If input behavior is subsequently changed, request a new physical verification. Do not mark other pending acceptance items as passed on the basis of this baseline.
