# M8C-R5: jungle environment art pass (phone first)
Baseline: `4a84308752a2cf83e5cfe8fc5d278ca6f6dc82ca`.
Branch `m7b-cutout-foliage`, repository Om-Anand-1208/PainterEngine.
User Codex configuration: GPT-6.1 Terra Extra High. Android primary; Galaxy M05.
Read `AGENTS.md`, both R4 reports, `M8C_R5_HANDOFF.md`, `SOURCES_M8C_R5.md`,
`m8c_r5_code/INTEGRATION.md` and all supplied code. Inspect the actual private
art board and jungle frame before working. Keep references excluded locally;
never commit or ship them. No third-party downloads or package installs
without explicit approval. Keep the user's phone-only testing requirement:
desktop host may author assets and cross-compile; device tests on authorized
M05 only. Offline asset integrity checks are authoring/build checks, not
engine tests. Do not run desktop engine tests or 15-minute runs. No main merge.

## A: preserve the water work
Keep clear/jade/bright/legacy water choices, calm/breeze/windy variants,
four overlapping impact/wade/stroke rings, diving and resurfacing.
Do not resurrect rejected droplets. Preserve R4 asset and launcher behavior.
Read actual latest R4 phone captures; no assumption of artistic approval.
Do not rewrite water or introduce refraction in this assignment. Existing
opaque surface is a known limitation. Avoid changing underwater caustic
and shoreline geometry in the first terrain comparison.

## B: make a controlled terrain candidate first
The existing 76x76 terrain selects one material per cell, with visible
hard grass/sand/rock boundaries. Use bake_terrain.py on committed R4 GLB
to create a separate R5 GLB using actual existing materials. It keeps
positions, normals, indices and transforms and substitutes global UVs and
one offline-blended RGB base-colour map; no runtime shader complexity.
Run verify_asset.py as an offline authoring check. Review exporter naming,
texture coordinate orientation, sampler, base factors and importer support.
If the guarded converter rejects the asset, investigate and adapt, don't
ignore its checks. Start with 1024, compare 2048 only if close range suffers.
Preserve original R4 scene as a control. No claim of memory reduction:
old unused images are retained in the candidate container. Audit actual
uploads, not only GLB file size. Large baked atlas is a bounded study; world
scale will need chunked or tiled materials. Inspect seam at mesh borders,
sand wet edge, path and steep terrain at 1x/3x and moving views.
Integrate an explicit `jungle-r5` scene in Android and preserve default.
See INTEGRATION.md for exact code paths and expected behavior.
Capture same camera, fixed phase, preset, wind and water style on the phone.
Do not declare artistic approval from smooth transitions alone.

## C: art production, not more copies of old objects
After the isolated comparison, author a separate second candidate. Preserve
the terrain-only candidate. Use installed Blender/Krita/GIMP with editable
sources; AI-assisted original source images may be used if available and
user-authorized, mark provenance. Use previously approved CC0 controls
only within their recorded license. No new packages/assets without consent.
Use private reference for evaluation only, not pixel extraction for textures.
1. Mountains: break the ring of green smooth slopes with layered rocky
   escarpments, asymmetric ridges, exposed strata, vegetation at ledges and
   a far mountain silhouette. Author 2–3 coherent cliff variants rather than
   scattering repetitive boxes. Geometry for silhouette, painted base colour
   for strata and detail. Preserve existing walkable area and lake profile;
   any new solid near route must have matched collision and terrain contact.
   Do not use far cards with visible rectangular edges.
2. Jungle: at least 3 visibly distinct species silhouettes (broad-canopy,
   palm, fern or layered shrub), actual varied asset geometry and leaves.
   Current placement kinds fern/broadleaf/flowers all instantiate one model;
   make selection real. Use uneven clusters, foreground framing, midground
   gaps, hanging vines, flower groups and leaf litter, not uniform density.
   Reuse existing planting data where possible; if trunk positions or scale
   change, derive collision metadata from the same authored transform.
   Paint lime/yellow-green illuminated foliage and cool green shadow colour
   without baking a fixed sun direction into every leaf. Consider canopy
   normal transfer, verify double-sided normals and silhouette on device.
3. Ruins: one focal asymmetrical partially collapsed temple facade behind
   the lake; supported stairs, layered cornices, chipped stone, carved
   ornament and vines. Keep other arches as background details. Avoid
   floating stone, unsupported lintels, passage collision. Keep walkable
   route and sightlines. At least two motif types and controlled scale.
4. Underwater: recognizable rock clusters, aquatic leaves in varied groups,
   some submerged masonry, actual lakebed contact. Keep swimming bounds
   and caustic approximation. Do not pretend true transparency exists.
5. Lighting: compare current vs existing anime tone and PCF options using
   matched camera and scene. Prefer warm sunlight/cool shadows and clear
   foreground, lower fog only if necessary; retain sky panorama and avoid
   global oversaturation. All palette decisions must be inspected in motion.
   Don't add postprocess or expensive runtime shader unless needed and
   separately measured. No fixed beauty score based on image statistics.

## D: phone evidence and user acceptance
Build with PAINTER_PHONE_TESTS_ONLY=1 and existing Android toolchain.
Only use authorized phone; avoid unrelated apps, personal files, system
changes. Confirm final installed APK hash. Short controlled scene captures:
shore, oblique, zoomed foliage, ruin passage, surface, underwater, reverse
view and a brief walk. Both landscape orientations if feasible. Verify
movement, RUN/JUMP, pinch, wade, dive/UP/SURF, ring events, all water styles
and wind selection, quality menu switching in water, reset and Home/return.
Targeted ARM64 checks for changed production code; no desktop tests.
Run brief Low and Medium fixed-condition performance checks if practical;
record GPU and render-return separately from display cadence, battery temp,
thermal status and exact hash. Do not impose 30 FPS as art approval or
spend this task optimizing every asset, but report budget misses. Previous
Medium GPU 41.926 ms was an earlier R4 build, not the current build.
No 15-minute tests. If device disconnected, report NOT RUN.
Keep actual unretouched screenshots in docs/evidence/m8cr5. Compare with
private reference locally. User must explicitly approve final art; do not
claim matching style merely from new geometry or functional tests.
Write docs/M8C_R5_REPORT.md with source/asset hashes, changes, provenance,
screenshots, known limitations, exact test scope. Push same branch, do not
merge main or begin M8D. Record whether each stage completed.
