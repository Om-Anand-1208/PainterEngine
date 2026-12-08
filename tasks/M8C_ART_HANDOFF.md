# Revised PainterEngine M8C: art first
The rejected original blockout had the correct objects but flat sandstone, simplistic cliffs, opaque striped waterfalls, sparse repetitive plants and empty symmetry. It did not match the original 24.126-second video. This replacement places the exact Desert Ruins source frame and annotated crops at the centre of the art gate. Supporting Jungle Discovery and Coastal Journey frames show foliage, water and depth. The references are private, not assets; no right to redistribute established. Keep private folder out of Git and APK. New hero panel is a controlled test only, 2 draws / 1122 triangles; same geometry across plain stone, neutral cavity relief and microrelief. Local CPU renders confirm baked motif reads better in the third candidate, but remains far simpler and flatter than reference, and baked directional detail is fixed. There are visible small masonry gaps and no actual Vulkan shadows. Do not adopt blindly or mistake the prototype for a beauty target.

## Package contents
- `m8c_art_private/ART_TARGET_BOARD.jpg`: exact target with four close crops + rejected blockout, private.
- `m8c_art_private/desert-ruins.png`, `jungle-discovery.png`, `coastal-journey.png`: original source frames.
- `m8c_art_evidence/hero-comparison.png`: actual local CPU-rendered matched variants; not target.
- `m8c_art_evidence/generated/hero-{control,neutral,micro}.glb`, PNG materials and authoring height.
- `paint_relief.py`, `hero_panel.py`, `retexture_glb.py`, `compare_captures.py`, `render_comparison.py`, `test_art.py`, reused exporter and preview tools.
- `M8C_ART_REVIEW.md`, `SOURCES_M8C_ART.md`, `M8C_ART_FIRST.md`: target, research, implementation and acceptance.

## Local verification and limitations
Ran Python deterministic regeneration, normals, winding, indices, matched geometry and non-destructive GLB opaque material replacement/rejection tests. Generated actual GLBs and six front/oblique CPU views. No native engine build or mobile tests performed; Blender not present here; no CC0 texture downloaded. Research links verified, no external runtime source/assets imported. The optional source-input path is not a proven painterly conversion pipeline. All proposed dimensions/budgets are experimental design decisions. M8Q 66/66 baseline and outstanding checks are reported by Codex, not independently rerun. No remote writes. Defer 15-minute tests until representative world. The actual original frames and review board remain private.

## Commands
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M8C-Art-First-Codex.zip
python3 tasks/m8c_art_code/test_art.py
python3 tasks/m8c_art_code/hero_panel.py --output /tmp/painter-hero
codex "$(cat tasks/M8C_ART_FIRST.md)"
```
Expected baseline b56faef. Existing NumPy/Pillow required; no installation without user approval. The new zip is standalone; don't run the old M8C.md. Preview original coupon in current engine (compatibility pending):
```bash
./build/debug/painter_engine --asset tasks/m8c_art_evidence/generated/hero-micro.glb --lighting shadow --art standard --environment daylight --daylight-style anime --clouds on
```
The full hero art corner must be created and verified through production. User should inspect final actual screenshots, not the CPU coupon alone. See rubric. Commit public code and original/verified licensed assets only; never stage private reference frames/boards, even if Git ignores them. If Codex can't access image files visually, ask user to supply visible screenshots in its interface or report visual gate pending; don't fabricate image inspection. No 15-minute soak. No merge main. No M8D until artistic direction accepted.
