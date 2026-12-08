# M8C-R2: art-production methods, lighting and foliage controls
Pinned baseline df67e4eeb8d1367a5c9a2a56b1e65137792acb34 on m7b-cutout-foliage.
User runs GPT-6.1 Terra Extra High. Android first, Galaxy M05 reference device,
native C++20 Vulkan renderer, first-person explorable anime world.
M8C remains incomplete. No artistic approval. No M8D.

## Private references and current evidence
Restore the included `tasks/m8c_art_private` locally, inspect ART_TARGET_BOARD.jpg,
desert-ruins.png, jungle-discovery.png and coastal-journey.png. Keep directory
untracked: use local .git/info/exclude and explicit staging, check git diff
--cached and APK contents. No reference pixels as textures, no external upload.
Read docs/M8C_ART_REPORT.md and inspect actual v2, v4 and rejected corner captures.
The old blockout and the new corner are rejected; do not expand either.
No third-party downloads or new software without explicit user approval.
Two candidate CC0 plants are listed in research; these are proposed, not the
unidentified two requested by the earlier agent. Verify license and approval
for the exact files before downloading. Do not assume tutorial assets are free.

## A: study real artists' workflows before creating new scenery
Read SOURCES_M8C_R2.md. User supplied YouTube https://youtu.be/vwfZ20NyHhg;
assistant could not retrieve title, channel, transcript or video. Try via
authorized public access if available, or obtain title/channel/transcript
from user; do not pretend to have seen it. Record exact methods and applicability.
Trung Duy Nguyen's written anime foliage tutorial independently verified:
canopy normal transfer, alpha cutouts, controlled color ramp, artist composition.
Study Blender workflow for offline authoring, not replacing native Vulkan.
Use Krita/GIMP/Inkscape for paint passes where possible; no random noise-only
replacement. Blender material nodes do not automatically survive GLB export.
No copyright asset copying from tutorial video.

## B: matched production renderer controls
Run supplied tests and generate foliage GLBs. Compare same geometry, textures,
camera, sun, cutoff and mip policy using existing shading. The volume normal
experiment is ONLY a control. Current shader flips normals on back faces;
check both sides and mirrored orientations. If developing a dedicated
volume-normal foliage material, use explicit material opt-in and a consistent
normal convention; don't globally disable backface correction or identify
all MASK surfaces as leaves. Preserve alpha masks, shadow casting, diagnostic
depth and old materials. Capture 4 camera directions at two light directions,
near/far and motion. No camera-facing billboards until independent motion/
shadow checks; static varied cards first. A good plant silhouette is required.
Use existing original foliage or approved CC0 control as basis for actual
painting; compare botanical source to stylized derivative; log provenance.

Generate candidate shadow_scene.frag with prepare_shadow.py. It uses 4
nearest texel comparisons then bilinear weights, specialization ID 4 default
false. Integrate this opt-in on standard lit-shadow only; add bool32 map entry
and value, propagate setting through recovery/transaction state if exposed.
Keep default hard shadows, diagnostic output and previous modes unchanged.
Do not attach PCF to every preset by default. Audit textureSize/texelFetch
support and clamp border behavior. Existing light-space out-of-bounds remains
lit. Use existing bias, measure acne/peter-panning, test cutout shadows and
texel center equality, partial visibility, direction change and local-fit
edges at 512/1024; verify hard-disabled capture identity. PCF only antialiases
shadow edge; not physically accurate penumbra. Compare cost on M05.
Try brighter/cooler linear RGB palette candidates in art_math.py without
changing historical defaults; satisfy LightConfig ambient+direct<=1 per channel.
Compare neutral vs palette with same stone texture and same light direction.
Keep sky/fog separate. Report visible difference, not a beauty score.

## C: actual art authoring, not another procedural monument
Use Blender to produce an original bevelled/irregular carved sandstone segment
with multiple motif types and staggered masonry; use full surface UV mapping.
Do not put AO on a separate coplanar overlay. Bake to the same low-poly
target UV layout; inspect bake margins, seams and UV scale. Keep neutral
diffuse/color separate from AO, no direct baked sun shadow. If AO is folded into
base colour for current loader, bounded linear-light multiplier only; compare
unmodified base, subtle AO and changed sun. Reject obvious double-darkening.
The current Glb importer rejects normal/occlusion texture inputs; strip them
from runtime GLB deliberately. Research normal mapping as a later opt-in
feature; don't silently claim a normal bake is rendered. Can use real bevels
and artist-painted texture details today. Export actual GLB using supported
attributes, preserve originals and licensed provenance.
Develop a small asymmetrical scene with connected stairs/foreground, side
wall carving, layered ruin silhouettes, planted cracks and a water accent,
rather than an isolated plaque in empty space. Begin with one attractive
composition and test oblique and first-person-height views. Reuse modular
assets; keep scene bounded (8–15 m playable area if ready).
Do not claim success merely for adding repeated polygons or props.
Target: original private Desert Ruins visual language: bright sandy-gold
stone, cool shaded surfaces, ornamental depth, lime-green sunlit leaves,
blue sky, saturated turquoise and violet accents, coherent depth.
Compare unretouched actual Vulkan output to private frame locally.

## D: acceptance and performance
67/67 previous desktop suites reported (Release/Clang rerun after final change),
34/34 CPU sanitizer, 33/33 llvmpipe subset. Preserve all. Add tests for
any production change, SPIR-V Vulkan1.1, real GPU readbacks and historical
disabled-path identity. Test Android APK with authorized phone; reconnect
if needed, verify Home/return, lock/unlock, pinch, movement and quality
settings. No 15-minute runs. Short interleaved Low/Medium matched controls
including GPU pass spans, render-return cadence, display timing if available,
PSS and thermal status; keep same shadow/effects when isolating filter cost.
Stop on previous safety threshold/discomfort. No performance claims from CPU.
If art still falls short, mark rejected or experimental; user approval
required. Preserve old assets, no main merge. Push branch; report actual work
in docs/M8C_R2_REPORT.md. Do not begin M8D.
