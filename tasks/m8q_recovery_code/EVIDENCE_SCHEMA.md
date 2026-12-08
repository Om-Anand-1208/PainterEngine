# Transaction evidence contract
Generate sanitized JSON from a real instrumented test. Never fabricate rows or
feed synthetic fixture results to the production report. The validator is only
a bookkeeping check. `commit`, `apk_sha256`, `device` identify the actual tested
build and target. For desktop use `apk_sha256: "not-applicable"` and supply
binary SHA separately. `cases` is an array. Each row records unique `id`,
`kind` ("injected" or "success"), `before`, `requested`, `after` configurations
with keys tier, scale, shadow, fps, clouds, water; `result`, `injection_reached`,
`saved_before`, `saved_after`, `wsi_before`, `wsi_after` (monotonic WSI creation
generation, not raw handle), `pose_preserved`, `frames_after`, `validation_errors`.
For actual Android without validation layers, do NOT supply zero as if it were
validated; report unavailable separately; this strict validator is for the
validation-enabled desktop matrix. Desktop test can exercise a production
quality command with a fixed pose and a preference-state test double; clearly
label what is simulated versus real. Each failure must be reached, then render
120 frames on the old resources, and then retry successfully. Include explicit
resource creation/destruction counters and checksums/readbacks independently.
Rows for each failure stage, not just one per transition, are required by task.
