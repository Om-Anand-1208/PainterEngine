# Finish R5 — actual environment art, phone-only runtime verification
Baseline 699bc4d406dfa71e0ab6cf2becb44f36a6acdcac, branch m7b-cutout-foliage.
Use user's GPT-6.1 Terra Extra High configuration. Android first, M05.
Do not start M8D. Do not merge main. Do not run desktop engine tests or
15-minute soaks. Offline art authoring, asset inspection, Android builds
and mandatory packaging/shader compile steps are allowed. Run runtime tests
on the authorized phone only. Do not download packages/assets without approval.
Keep private references local, never commit or stage them in APK.

## A. Inspect the target and actual controls
Read docs/M8C_R5_REPORT.md and M8C_R4_WATER_REPORT.md. Inspect the private
ART_TARGET_BOARD.jpg and jungle-discovery.png. The supplied original R5
screenshot is still sparse, flat and repetitive. Terrain blending is useful;
the 1024 atlas has only about 27 texels/m, so closeups remain an open issue.
Keep the R5 atlas and all R4 water styles, wind, impact rings, dive and HUD.
Rejected droplets remain off. No new water shader or renderer rewrite.
Create a separate `jungle-r5-art` candidate; default launcher unchanged.

## B. Use the supplied actual assets, then author better ones
Run generate_art.py to regenerate the add-on. It has 7 material-batched
draws, 10013 triangles, layered irregular cliff forms, supported broken
temple walls/columns and small reliefs, folded broadleaf/fern/flower meshes
and submerged masonry. It is a geometry/material starting point, NOT art
approval. Use compose.py to append to the exact R5 asset; output is new.
Do not use generate_m8a_terrain.merge on R5: that helper rejects rotation
and scale on nodes. The provided append tool preserves existing records
and binary prefix. It was exercised on a synthetic GLB, NOT actual R5.
Inspect importer compatibility and size; no unsupported extensions.
Do not copy private artwork pixels into textures.

Prioritize one compelling shore-facing composition. In Blender, sculpt or
edit cliff profiles, break hard regular rock bands with meaningful strata,
add varying slopes and greenery rooted in cracks. Backdrop shapes should
not resemble smooth cones or uniformly spaced towers; retain sky and
layered depth. Ensure outside-boundary forms do not intrude into the playable
area, float, or enlarge local shadow bounds excessively. Test silhouette
from spawn, both shores, 3x zoom. Refine existing approved original/CC0
material sources and intentionally painted textures rather than noise.
Use actual foliage shapes and texture painting; no repeated uniform fans.
The foreground plants are deliberately geometry controls; inspect and
improve silhouettes, colour variations, botanical anatomy and leaf normals.
Use 3 different species, lush clusters beside the route, exposed roots and
flowers. Preserve open walking space. Do not simply add hundreds of cards.
Remove/reposition overlapping existing plants if needed; preserve tree
collision consistency and generate new placement/obstacle metadata.
Temple behind focal arch must read as one connected ancient sanctuary:
vary silhouettes, broken supported walls, layered masonry, ornamental
bands, carved relief, vine and moss. Keep centre opening accessible.
Avoid floating rubble, coplanar overlaps and disjoint decorations.
Refine the underwater rocks and aquatic plants, add submerged ruins in
clusters. Avoid grid caustics. Do not claim transparency or refraction.
Use existing lighting controls for matched warm/cool study; preserve sky,
adjust mist only as a documented opt-in if necessary. Target the private
art board, not the schematic or numerical counts.

## C. Integrate
Read INTEGRATION.md. Register new scene everywhere: native R4 family helper,
new collision branch, Android accepted scene preset, scene filename mapping,
package-android.sh copy list and PainterAssets.REQUIRED staging list.
R5 staging bug must not recur. Verify app-private staged file, hash and
first frame. Do not alias R5 to new asset or change default. Preserve
water mesh name and count. Generate collision header from exact final
geometry, audit plant collisions and underwater movement. The add-on
metadata only covers its temple solids, not final authored art.
Do not add raised traversable floors without corresponding floorAt inputs
and step/jump checks. Original R5 terrain and water geometry should stay
unchanged for this pass. Separate visual study from any unavoidable geometry
change, with explicit reason and baseline.
Read the old R4/R5 test tools, use existing APK packaging with
PAINTER_PHONE_TESTS_ONLY=1 if supported. Verify exact installed APK hash,
no private references in archive or staged git changes.

## D. Phone-only verification
Capture actual unretouched R5 and candidate screenshots on SAME final APK,
same camera, phase, preset and water style. Record camera metadata. Views:
spawn, left/right shore, temple approach, temple close, near-leaf close,
grazing ground, 3x zoom, underwater, sky/up. Compare private target locally.
Capture normal motion including both shores and temple route; not only
a fixed hero screenshot. Ensure no visible texture seam/alias/coplanar
flicker, no inaccessible central path, no obvious clipping. Test entry,
impact ripple, wading, swim, dive, surfacing, reset; all three styles and
legacy remain selectable; calm/breeze/windy remain available. Short
Home/return, lock/unlock, landscape orientations and quality changes in
water. Physical gesture checks require user confirmation, not synthetic
input substituted. Keep controls, default scene and historic presets.
Run short interleaved Low/Medium tests (same scene and separately isolate
geometry with matching scale/shadow/effects if possible); actual GPU spans,
display timing where supported, PSS and battery/thermal status. Stop on
existing thermal thresholds or discomfort. Prior R4 Medium 41.926 ms is a
warning; do not promise 30 FPS. No 900-second run. If candidate is too slow,
reduce draw overhead, masked coverage and triangle count while preserving
silhouette. Record actual draw items/submitted tris, image allocations,
APK size, memory and timing. Run relevant existing Android-executable
checks; no full desktop regression claim. Report missing gates.

## E. Deliver
Finish at least a coherent visible composition before calling the art pass
implemented; don't stop at merely integrating the seven supplied meshes
or adding another terrain filter. If visual fidelity still falls short,
report it honestly and preserve candidate separately. User approval
required. Save docs/M8C_R5_ART_REPORT.md with actual captures, limitations,
source and APK hashes, provenance and exact reproduction commands.
Push branch; do not merge main or begin M8D. No 15-min tests.
