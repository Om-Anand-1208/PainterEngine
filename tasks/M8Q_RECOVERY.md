# M8Q-R: transactional quality recovery and static closeout
Repository: Om-Anand-1208/PainterEngine
Branch: m7b-cutout-foliage
Baseline: 7d72c2321fab1d5f3ad5d548f1d0189b69512165
Codex configuration: user uses GPT-6.1 Terra Extra High. Use coherent
implementation, debugging and validation rather than fixture-only output.
Primary target: Android, Samsung Galaxy M05; Linux native development.
Long-term: explorable first-person anime world. Latest 24-second video is
primary art target; older 14 clips are private content references.

Read AGENTS.md and docs/M8Q_REPORT.md first. Verify branch/HEAD and clean
working tree. No new dependencies/packages without approval. No merge main.
No publishing private reference media or device IDs. No root, thermal
protection changes, unrelated app operations or personal data.

## Stage R1 (mandatory): real transactional production quality changes
Run provided standalone tests, inspect integration guide and generate proposed
diff against pinned files. Adopt and improve it. Keep native WSI unchanged on
manual scale/shadow changes. Complete all mandatory adjustments in
INTEGRATION.md. Implement actual resource ownership, single commit and
exception routing. Existing old-swapchain retirement rules forbid assuming
oldSwapchain offers rollback. Do not stop at a toy test.

Use render-thread safe boundaries before acquire/reset of submission fence.
Verify native swapchain generation does not change across preset changes
without resize or surface loss. Old framebuffers must be destroyed before
old views, old shadow layout remains alive through old pipeline destruction.
Make rejected transaction preserve config, effects flags, HUD, zoom, pose,
saved preferences and existing renderer; show a failure status. No new
allocation per normal frame. Bound candidate peak allocations; report bytes.

## Stage R2: production verification
1. Baseline 63/63 (each GCC Debug/Release, Clang Debug with correct -C Debug
   if multi-config), sanitizer CPU 33/33, llvmpipe Vulkan 30/30. Preserve
   tests, BUILD_TESTING=OFF, spirv-val target Vulkan 1.1.
2. Add controlled live failpoints for every candidate creation stage, not
   just constructor cleanup. Exercise Medium->Ultra, Ultra->Low, Low->Medium
   including same-shadow and changed-shadow paths, direct/composite in both
   directions. Inject fail after each allocation stage, verify old WSI,
   active config and state survive and render >=120 valid frames, then
   retry successfully. Validate same current WSI creation generation across
   changes. Actual GPU readbacks compare old configuration before/after at
   fixed camera/phase; check colour, depth winner, shadows, sky, water, cutout,
   orientation and native HUD, with both in-flight slots reused.
3. Verify Vulkan synchronization validation on Intel and llvmpipe; collect
   actual failpoint IDs, resource counters, captures, error logs. No assertion
   that CPU simulation alone proves rollback. Preserve historical direct
   byte-identity when possible, record any exact-depth tie differences.
4. Test genuine window resize/minimize/restore/close on Wayland and host
   XWayland. Actual WSI surface-loss path separate, bounded retries and
   last committed state. No attempt to acquire a retired swapchain.
5. Build final APK, install only on authorized M05. Check current-build
   controls, physical pinch in both landscape orientations (ask user to
   perform physical review; instrumented events do not establish human pass),
   settings at 2x zoom, RUN/JUMP, reset, lock/unlock, five Home/return
   including 30-second background. Verify no rendering while suspended and
   phase continuity. Verify saved preference rejection/corruption and failed
   save handling without personal file access. Debug injection only if safe;
   never force true OOM or device overheating.
6. Compare selected interleaved paired scale/preset runs (>=3 repeats if
   practical) on final hash, pool + valley: 65/100 with same shadow/effects,
   Medium/30, High/30. Optional existing architectural stress control only
   if already importable; don't build M8C here. GPU spans and display cadence
   separate, p95, memory, thermal, candidate overlap and reconfiguration
   latency. Include missing metrics honestly. No need to rerun all 14 cases.
7. Supply standalone matched 900-second pool Medium/30 and valley Medium/30
   commands using existing soak script. User may run separately to save
   Codex usage; no claim until complete on final APK unchanged settings.
   Follow existing 40C battery or thermal>=3 stop and user discomfort stop.
8. Keep AUTO N/A if reliable GPU work timing or any static gate remains open.
   Do not enable adaptive resolution merely because policy tests pass.

## Deliverable
docs/M8Q_RECOVERY_REPORT.md, updated docs/STATUS.md and M8Q_REPORT.md as
appropriate, actual logs, source and APK hashes, targeted evidence, explicit
PASS/FAIL/NOT RUN gates. Build, commit and push existing branch; don't merge.
If static blocker is fixed but human/soak tests pending, report precisely.
Do not start M8C. Next task is Desert Ruins visual benchmark, not another
generic renderer rewrite. Preserve old APK measurements as historical.

## Commands
See M8Q_RECOVERY_HANDOFF.md for terminal commands and SOURCES.md for research.
