# PainterEngine — M4-R baseline update and next step

The Debug baseline passed 13/13 tests and all 11 physical input and window lifecycle checks passed, according to the user's terminal output and manual report. The previously outstanding physical keyboard and mouse check is now satisfied for the tested build.

M4-R final acceptance remains open: the existing task still requires per-block GPU confirmation of the arch discrepancy and explanation of the residual pixel, remaining importer and numerical boundary checks, PNG profile and failure-path checks, additional mip/filter tests, resource-lifetime verification and final regression. Do not start M5. No additional dependencies or replacement source code are needed at this point.

## Commands

From the engine root (the earlier M4R-Final-Codex package must already be extracted):

```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
unzip -n ~/Downloads/PainterEngine-M4R-Baseline-Update.zip
mkdir -p docs/evidence
cp /tmp/painter-m4r-final-baseline.log docs/evidence/m4r-final-baseline.log
codex "$(cat tasks/M4R_FINAL.md)

Read tasks/M4R_MANUAL_RESULTS.md and tasks/M4R_BASELINE_HANDOFF.md as additional evidence. The user has physically verified all 11 controls and window lifecycle checks. Record this in STATUS.md and the final report. Continue the outstanding acceptance tasks only; do not start M5."
```

If the /tmp log is missing, omit the cp command and use the evidence in tasks/M4R_MANUAL_RESULTS.md. If Codex is already running, ask it to read the two new Markdown files and continue tasks/M4R_FINAL.md, incorporating the manual results.

After Codex completes the assignment:

```bash
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build/debug --output-on-failure
cat docs/M4R_FINAL_REPORT.md
```

Provide the final report and updated source ZIP for review. The assistant has not independently run the engine, and the current terminal output does not establish that any new final-acceptance checks are implemented. This update supplements, rather than replaces, the existing closeout task.
