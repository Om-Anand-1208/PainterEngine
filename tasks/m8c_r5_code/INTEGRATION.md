# R5 integration notes
The asset converter is independent of engine code and preserves R4 geometry.
It has not been run against the actual committed GLB in the assistant's
runtime; use the existing local source. No new dependency beyond existing
Python/numpy/Pillow. Inspect source PNG encoding and renderer sampler.
Atlas uses XZ world coords, +Z goes toward image bottom (glTF origin top-left).
It uses sRGB decoding, periodic bilinear source sampling and continuous
weights, then sRGB encoding. Existing source material factors are included
in baked pixels and reset to white only on cloned terrain materials. Do not
bake shadow or fog into albedo. This is a candidate for one 38m patch, not
a universal terrain material architecture. Texture footprint 1024² RGBA8
with full mips is ~5.33 MiB (2048² ~21.33 MiB), excluding alignment and
existing uploads; audit actual resource usage. Near detail may be blurred
at ~27 texels/m with 1024. A future chunked texture or detail shader can
address it after art acceptance. No changes to physics or water in phase B.

Exact baseline anchors:
- src/main.cpp `isR4JungleScene` at line 74 recognizes only
  jungle-lake-r4.glb. Extend it to recognize jungle-lake-r5.glb, preserving
  existing R4 branches for water flags, scene layout, collisions, style
  overrides, wind, swimming and sky. Search all direct string comparisons.
  R5 initially uses identical geometry and collision placement, so reusing
  R4 metadata is valid. For later scene geometry changes, introduce
  explicit R5 metadata rather than silently applying old collisions.
- android/app/src/main/java/org/painterengine/mobile/PainterActivity.java:
  add jungle-r5 to whitelist, map to jungle-lake-r5.glb before R4 ternary,
  treat as R4 family for exploration, painted sky, water and wind settings,
  atmosphere, effects and camera. Preserve launcher default jungle-lake.
- scripts/package-android.sh: add candidate asset mapping next to R4 GLB.
  Keep existing waters, shaders, R3/R4 and all legacy scenes. Check
  generated manifest and APK; private references excluded.
- No direct production edits supplied. Implement and review these small
  changes on the verified baseline. Preserve transactional quality recovery,
  Android lifecycle and current first-person controller. If source has
  moved, compare diff and adapt rather than force reset.

Offline authoring:
```
python3 tasks/m8c_r5_code/bake_terrain.py  assets/demo/m8c-r4/jungle-lake-r4.glb  assets/demo/m8c-r5/jungle-lake-r5.glb --size 1024
python3 tasks/m8c_r5_code/verify_asset.py  assets/demo/m8c-r4/jungle-lake-r4.glb  assets/demo/m8c-r5/jungle-lake-r5.glb
```
Output terrain.png is an intermediate art source; don't package unnecessarily.
Build after integration:
```
PAINTER_PHONE_TESTS_ONLY=1 ANDROID_HOME="$HOME/Android/Sdk"  bash scripts/package-android.sh
```
Use existing packaging script install instructions and authorization. On
USB phone after APK installed:
```
ADB="$HOME/Android/Sdk/platform-tools/adb"
"$ADB" devices -l
"$ADB" -d shell am force-stop org.painterengine.mobile
"$ADB" -d shell am start -n org.painterengine.mobile/.PainterActivity  --es painter_scene jungle-r5 --es painter_run interactive  --es painter_explore on --es painter_water_style clear --es painter_wind breeze
```
Use matching scene jungle-r4 for control. Existing fixed-phase capture
harness and supported extras should be checked in source before use.
Contact sheet script combines actual matched phone screenshots without
retouching; no claim that it measures presentation FPS or shader correctness.
