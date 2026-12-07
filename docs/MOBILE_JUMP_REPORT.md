# Android exploration: jump control

A visible JUMP button beside RUN triggers a single grounded jump, with gravity and landing on the existing selected walkable surfaces. Movement and RUN can be combined with jump; further jump taps in the air do not start another jump. RESET clears airborne state. The camera follows the player in either perspective. This remains a simple exploration prototype: the mannequin does not animate and the existing selected-ground and authored-obstacle collision model does not provide general overhead collision or a physics engine.

The user-run previous-build 15-minute test is recorded in [M8_MOBILE_CONTINUE_REPORT.md](M8_MOBILE_CONTINUE_REPORT.md#user-run-15-minute-test). The later jump APK has not had a 15-minute sustained run.

[Source checksums](evidence/mobile-jump/source-sha256.txt).

## Verification

- Actual Galaxy M05: injected taps produced takeoff, apex and landing in both views. The recorded apex heights were 0.9586 m in third person and 0.9600 m in first person; [sanitized measurements](evidence/mobile-jump/jump.json) and [cropped screenshot](evidence/mobile-jump/jump-button.png). This is an automated test, not a human assessment of jump feel. The first test harness used mismatched host/device time filtering and missed a takeoff log; after switching to a preexisting-log comparison, both tests passed.
- GCC Debug: [59/59 tests](evidence/mobile-jump/ctest-debug.log). The new explicit-check test exercises concurrent movement/RUN/jump, single-press input, apex, airborne retrigger rejection, ground-height changes, landing, reset and HUD bounds. Focused [Clang](evidence/mobile-jump/ctest-clang.log) and [ASan/UBSan](evidence/mobile-jump/ctest-sanitize.log) jump tests passed.
- APK packaging succeeded with Vulkan 1.1 SPIR-V validation, structural audit, signature verification and 16 KiB alignment. The installed and Downloads APKs match SHA-256 `a4433f5535a4088913465d650e76263e78a2e486ebe2b1fa1faa633cccab5d7d`.
