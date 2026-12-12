# M8C R5 authored-art pipeline continuation
Baseline 6cfe2d4d9478d4ac49dcc4cec6f3281106a72c56 on m7b-cutout-foliage.
Model workflow: GPT-6.1 Terra Extra High (user stated). Native C++20 Vulkan,
Android first, Galaxy M05. No desktop engine runtime tests or 15-minute tests.
Read AGENTS.md, docs/M8C_R5_ART_REPORT.md, docs/M8C_R5_ULTRA_REVIEW.md,
SOURCES_R5_PIPELINE.md, r5_pipeline_code/INTEGRATION.md, the supplied code
and private reference board. Keep all private frames local and excluded.

## Objective
Stop expanding the current procedural look. Actual Ultra screenshots at
100% render resolution still look generic low-poly: uniform trees, flat
plants, stretched cliffs, repeated basic stone, sparse teal underwater basin.
The next assignment is a replacement-based art pipeline, not another
additive terrain/renderer feature. Make a visually rich 3–5 m foreground
section at the bank, plus a better distant silhouette, before extending.
No gameplay expansion. Preserve water/wind/impact ripples, dive, swim,
run/jump, pinch, graphics menu, surface recovery and historical scenes.
The sky and water remain control assets, do not rewrite them.

## Phase A: isolate the material defect and inspect real authored inputs
- Current generator rgba() provides uniform 8x8 foliage materials and
  face() restarts UV coordinates per triangle; replace this workflow.
- Execute test_pipeline.py and generate control GLB. Import/render on phone
  at 1x and 3x, from opposite sides and grazing view. Compare existing
  control with continuous UV and smooth normals, then painted surface.
  The supplied original texture study is NOT the desired final art.
- Inspect all currently approved art sources already in repository/local
  research folders. Use existing artist-authored asset inputs where suitable.
  Check SOURCES for additional CC0 candidates; ask user before downloading
  anything new or installing packages. Do not stall on pending downloads:
  use the approved inputs, Blender texture paint/bake and supplied controls.
  No copying private reference pixels or using reference video as skybox.
- Investigate Comfee Mug material workflow and real hand-painted textures.
  Record what is directly observed, what is a proposed equivalent in Vulkan.

## Phase B: build a coherent hero view, replace not append
- Pick a bank section visible from player spawn. Art-direct the composition
  using the private Jungle Discovery and Desert Ruins frames. Place
  foreground broadleaf clusters with distinctly shaped/painted leaves,
  ferns with arched fronds, a small vivid flower grouping, weathered rocks
  and exposed roots. Avoid monochrome flat fills and repeating silhouettes.
  Correct continuous UVs, deliberate veins, broad hue changes and shadows.
- Replace simple cliff masses with 2–3 distinctive artist-shaped rock
  modules: layered fracture planes, irregular silhouettes, broad warm/cool
  rock colour, foliage concentrated at seams. Use approved existing source
  rocks or manually sculpt/retopologize; bake maps and compare.
  Background forms must not stretch UVs or appear disconnected.
- Replace the repetitive masonry in one view with authored decorative
  arch/pillar details (actual bevels, carvings, broken stones, grounded
  contact); keep passage and collision consistent. No duplicate gate
  hiding the earlier gate. Do not add a new full temple until hero passes.
- Underwater: do a separate small cluster with grounded rocks, shaped
  aquatic fronds, actual submerged structure, visible caustic control and
  clear hierarchy of near/far colour. Preserve existing water geometry
  and physics. If visibility too low, compare existing fog/absorption
  parameters as optional matched control, no new expensive effects.
- Lighting: compare existing daylight/tone/shadow filter controls at same
  camera after assets improve. Do not claim post-processing alone solves art.
- Capture actual phone views after each changed asset family, compare
  locally with original visual target. Iterate at least once on each
  visible rejected defect if possible. Report what remains undone.
- Keep a separate jungle-r5-authored scene. Do not silently switch default.

## Phase C: evidence and performance
- Before/after 1x, close-up, 3x, oblique, opposite shore, underwater, plus
  hero view on Ultra and Low/Medium. Same camera, phase, style/wind/light.
  Report screenshot paths, APK SHA, staging GLB SHA, effective quality,
  camera metadata, device thermal status. Keep unretouched phone output.
- Measure short Low/Medium on same camera and build; no 15-minute tests.
  Compare active draw and triangle counts, referenced texture bytes,
  real GPU pass spans and presentation cadence if available. Current
  art APK: Low median/p95 GPU 31.13/32.56ms; Medium 44.39/50.69ms.
  Target 33.33 ms total frame time; art priority but replace assets
  rather than increase cost without reason. No false FPS conversion.
- Verify phone entry, swim/dive/resurface, ripple, physical controls
  when user available, quality switch and Home/return on new APK.
  No unrelated app operations, root, thermal overrides or access to
  personal data. Stop for discomfort/existing thermal thresholds.
- Execute offline asset tests and compile/package APK. Runtime testing
  exclusively on M05. No Linux runtime tests/15-minute soak, per user.
- Explicitly separate numerical/technical success from user artistic approval.
  If art still below target, mark experimental/rejected. No M8D or main merge.
  Report docs/M8C_R5_AUTHORED_REPORT.md. Push current development branch;
  keep private references excluded from Git and APK. Do not commit private
  references, unapproved assets, or device identifiers.

## Reproduction
See M8C_R5_PIPELINE_HANDOFF.md. All supplied code is a tested offline control,
not a completed production integration. Build and test the actual replacement
candidate, do not merely return a report about generated leaf controls.
