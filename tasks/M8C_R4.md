# M8C-R4: jungle lake art direction and water/shoreline refinement
Baseline: 8e362245b2abf3d3315b6d49b1467e82e17c0961, m7b-cutout-foliage.
User workflow: GPT-6.1 Terra Extra High. Work in canonical PainterEngine repo.
Android first, Samsung Galaxy M05; existing native C++20 Vulkan/SDL3 renderer.
Art quality before optimization. No 15-minute runs, no unrelated engine rewrite,
no M8D, no merge main. Read AGENTS.md and docs/M8C_R3_REPORT.md. Preserve prior
lake as a control, and all earlier scenes, defaults and APK behavior.

## First: examine the actual reference and build
Open tasks/m8c_art_private/jungle-discovery.png, coastal-journey.png and
ART_TARGET_BOARD.jpg locally. They are private; exclude from staging and APK,
no external uploads or texture extraction. Compare the R3 desktop and phone
captures. R3 sky is substantially better than earlier flat procedural clouds;
keep its approved CC0 panorama and credits. The reference has layered vertical
ruins and waterfalls, bright contrasting foliage, deep foreground shadows,
rich turquoise water, intricate ornaments and colourful flower accents. The
new environment must remain a surrounding-mountains jungle lake with little
sand and scattered ruins, as user directed. Do not just recreate the exact
composition or add the reference characters. First-person only.

## A: repair natural shore and exploration, before adding more content
The old terrain is -0.14 m at and beyond lake edge, water -0.02 m, so a disc
ends above land. The provided bank/bed model crosses water at an irregular
radius, with shallow banks and a 2.8 m bed. Its 96-sided water plane extends
under dry banks; actual terrain occludes it. Run tests and prepare_r4.py; see
integration.md. Generate a separate jungle-lake-r4.glb, preserving R3 assets.
Inspect actual above/underwater and shoreline renders at multiple azimuths.
Use the actual triangulated floor for swim eligibility; do not use a hard
ellipse or invisible floor. Implement wading, depth hysteresis, smooth camera
entry/exit and dive depth floor clamp. Keep dry jump height, pinch and all
controls. Disable sprint/jump while swimming, UP and SURF keep their meanings.
Handle initial/reset state, entry from jumping, shallow dive, bottom, exit,
quality changes and surface recovery. Verify no camera immersion while dry,
no clipping through bank, no stuck player, no jumps across missing ground.

## B: refine water and local mist
Supplied GLSL candidate modifies only the new variant (explicit mode 3/4).
Implement and compare: lighter distance haze, very low mist close to water,
shallow/deep tonal contrast, animated two-direction derivative-filtered ripple
normals, interrupted shoreline glints, entry ring, approximate underwater
path absorption and caustic highlights. These are opaque stylized cues, not
true refraction. Preserve original pool and R3 water, including low tier.
Underwater attenuation must not accidentally disappear inside old fog-start
radius. Check both shader paths and shadow visibility.
Use bounded supplied splash simulation (48 droplets); integrate an explicit
small particle draw path if safe, using existing depth tests, no new heap
allocation per frame, no generic BLEND support required. For translucent
particles, create a dedicated correctly ordered pass/pipeline with depth
writes off; do not misuse MASK or add broad transparency support untested.
Fallback to ripple only if render integration incomplete; label limitation.
Emit on actual entry once and optionally on a surface swim stroke event,
not every frame; clear on reset, pause without advancing on background.
No full fluid solver, planar reflection, screen-space refraction, underwater
postprocess render-graph rewrite or FFT ocean now. If transparency is needed
for visual quality, propose a separately verified scene-color/depth path;
never sample an attachment being written without correct synchronization.

## C: art production (highest visual priority, not another blockout)
Use the existing R3 landscape as baseline. Inspect reference composition at
spawn and along walking route: foreground framing by plants, middle ground
lake and ruins, distant irregular mountains above canopy. Build two or three
contrasting tree silhouettes (e.g. tall jungle canopy, broad spreading tree,
small palm-like/fern foliage) using approved existing sources, local Krita,
GIMP, Blender and original painting. Current v6 trunks are repetitive and
leaf clusters too angular. Use varied leaf shapes, deliberate light/dark
brush groups, organic trunk/branch taper, selected warm highlights, moss and
hanging vines. Avoid photorealistic veins dominating the leaf. Do not just
increase leaf cards. Use planting.json as a placement control, not accepted
art. Keep clear approach and traversable shore; generate collision from same
placements, terrain and ruin geometry. Replace unused placeholder species
with actually authored assets. Add underwater rocks, aquatic plants and sand
patches with believable shading and no floating props. Add layered cliff
silhouettes and elevation changes outside traversal route; avoid symmetric
ring of hills. Prefer authored irregular beach shapes, grassy edges and
subtle sand texture blending or transition meshes over sharp checker cells.
Use a few ornamental partial ruins and one focal ruin with vine-covered
stones, varied relief, physically supported blocks and clear arch openings.
If feasible add one short animated waterfall accent from the hillside, with
painted streaks and bounded foam, not a requirement to simulate a river.
Keep original panorama; align warm sun direction to its apparent lighting.
Use existing opt-in anime tone and PCF4 as candidates; compare on/off. Don't
claim brightness changes equal hand-painted art. Make sunlit foliage rich
and warm and shaded leaves cool/deep green, not globally desaturated fog.
Use privately inspected reference images, not generic landscape screenshots,
for art review. Save actual unretouched Vulkan images, matched previous vs
new, multiple views (spawn, walking shore, close leaf/stone, across lake,
underwater shallow/deep, looking up through surface). No AI concept as proof.
User has approved three prior CC0 controls only. New asset downloads or
packages require approval. Verify licenses, record hashes and edits, do not
commit paid project files or private frames. Existing approved assets retain
provenance; AI-generated source art is labeled honestly.

## D: verification and handoff
Run supplied standalone Python/C++ tests, integrate production code and add
regressions on actual renderer. Reconfigure Clang so all 73 baseline tests
register, then GCC Debug/Release/Clang and new tests, sanitizers, llvmpipe
Vulkan selection, Vulkan 1.1 SPIR-V and BUILD_TESTING=OFF. Verify both
standard lit and shadow paths, opt-in flags, lake surface underside and depth,
masked geometry, shadow reception, and old disabled-path identity. Actual
GPU numeric checks for shoreline coverage/depth, attenuation close/far,
phase motion and underwater transition. Cover both quality paths and surface
rotation. Review no-op shader candidate compilation first. Test desktop
Intel/llvmpipe, Linux lifecycle, actual M05 APK, short guarded walkthrough
and if possible brief measured Low/Medium paired runs. No soak; no mandatory
FPS target during art exploration, report measured frame times if available
and don't silently omit severe performance regressions. User can verify
physical controls, diving and screenshots, including quality change while
underwater, background and resume, and reset. Stop for device discomfort or
existing thermal limits. Preserve 30/60 caps, HUD, saved settings, native WSI.
Record actual PASS/FAIL/NOT RUN, source and APK hash, screenshots and resource
counts in docs/M8C_R4_REPORT.md; update STATUS. Commit/push feature branch,
no main merge. Artistic acceptance requires Om's review, not test count.
