# PainterEngine — M7A review and M7B material/vegetation direction

## 1. Why the texture looks like camouflage
The screenshot reveals a genuine material quality problem, not a reason to discard the engine. The source archive M7A manifest has 106 matching entries. The old M4 diagnostic generator uses a 128×128 PNG, 2,300 random elliptical marks and seven earthy colors, without geological structure. M7A repeats it on every module with UVs based on local metres (0.5 repeats/metre) and four floor offsets. At a distance it suggests old stone; close up it resembles camouflage. Marks should describe material, not become material themselves. Preserve old fixtures; create separate better candidates. The previous approval was for the distant arch character, not a permanent approval of every surface close-up.

Actual user evidence:

![User close-up](m7b_evidence/user-stone-close.png)

![Actual M4 diagnostic texture](m7b_evidence/m4-diagnostic-stone.png)

![M7A actual overview](m7b_evidence/m7a-overview.png)

![M7A actual close view](m7b_evidence/m7a-close.png)

![M6 hybrid diagnostic](m7b_evidence/m6-hybrid-close.png)

## 2. Use online assets intelligently
Yes, use licensed photographs and models as inputs and controls. Your reference videos remain the target; source photographs provide material structure and original geometry provides silhouette. CC0 sources can be transformed; final release policy remains original-only until separately approved. No unlicensed social media images in assets. Sources (official pages): Poly Haven Stone Wall https://polyhaven.com/a/stone_wall ; ambientCG Rock001 https://ambientcg.com/view?id=Rock001 ; Poly Haven Tree Bark 03 https://polyhaven.com/a/tree_bark_03 ; ambientCG Leaf Set 013 https://ambientcg.com/view?id=LeafSet013 ; Poly Haven Forest Floor https://polyhaven.com/a/forest_floor ; optional Tree Stump 01 https://polyhaven.com/a/tree_stump_01 . CC0 license information: https://polyhaven.com/license and https://ambientcg.com/ . Asset page previews may not be CC0. Full shortlist and provenance template: M7B_SOURCES.md. Visual targets in chat are illustrative search references, not downloaded assets; local evidence images above are included exactly. No third-party files downloaded in this package.

## 3. The new pipeline
```
Licensed natural material / original geometry
              ↓
Offline stylizer: preserve structure, palette, oriented brush marks
              ↓
Tileable sRGB PNG + original GLB + provenance
              ↓
Existing Vulkan lighting, mipmaps and optional cheap hybrid
              ↓
Matched captures → human review → next bounded iteration
```
Stone: natural mineral grain and cracks, subtle controlled variation; avoid artificial camouflage and double masonry. Wood: bark/wood grain follows growth and object orientation. Foliage: actual irregular clusters, stems, layered silhouettes, not dots on spheres. Vines: curved stems, small attached leaves and organic distribution. Moss: patchy growth and small-scale texture. Use actual original meshes for the target, CC0 models optionally as comparison controls. A full material pipeline, not a universal filter. Exact reference match cannot be guaranteed from a video; artistic judgment is separate from technical acceptance.

## 4. M7B implementation checkpoints
1. Reference-driven material laboratory: raw vs two stylized candidates, old texture control, 512/1024 resolution tests, multiple views, deterministic settings and documented source files. Prefer offline stylization. Keep existing stone kit intact and add variants in a separate directory.
2. Original representative tree, vine, moss and wood beam/door with an overgrown courtyard candidate. Importer currently rejects non-opaque and double-sided materials; main and shadow pipelines use back-face culling. Start with opaque geometry; if using leaf cards, implement glTF MASK and double-sided paths deliberately, with equivalent color/shadow discard and GPU tests. BLEND and full PBR deferred. See https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html .
3. Compare real screenshots, motion, resource cost, and user feedback. No M8 or gameplay yet. Preserve all 30 prior tests; run final test matrix and document results. Detailed requirements in M7B.md; human review in M7B_REVIEW_TEMPLATE.md.

## 5. Commands to execute now (Fedora)
No mandatory system installations. Optional offline Pillow/NumPy tooling may require installation with approval; keep it out of runtime dependencies. Download this ZIP to Downloads, then:
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
sha256sum -c docs/evidence/m7a/source-final.sha256
unzip -n ~/Downloads/PainterEngine-M7B-Codex.zip
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
codex "$(cat tasks/M7B.md)"
```
Expected old baseline: 30/30 tests; investigate mismatches or failures before edits. If Codex already running, instruct it to read M7B.md, M7B_HANDOFF.md, M7B_SOURCES.md and the review template, use licensed inputs only, implement the bounded material and foliage work and stop for review. Do not start M8.

Optional existing courtyard comparison:
```bash
./build/debug/painter_engine --asset assets/demo/m7a/ruined_courtyard.glb --lighting shadow --art standard --courtyard-view close
```
After implementation, use the exact new asset commands recorded in docs/M7B_REPORT.md (not yet implemented). Run the build and CTest commands again and `cat docs/M7B_REPORT.md`. Fill in the review template with observed results, share report, archive and actual screenshots.

## 6. Status, measurements and limitations
M0–M5 accepted on tested Linux configurations; M6 stone-only distance gate passed historically but foliage/wood unapproved, new close-up needs revision; M7A implemented and tests passed per supplied report, courtyard visually unapproved. M7B proposed; M8 and gameplay not started. Reported M7A 79 draws and 4,668 triangles per pass, median-of-medians 0.272 ms GPU for fixed 1600×900 small scene, GCC Debug/Release and Clang Debug 30/30, CPU sanitizer 17/17. Not open-world benchmarks. Historical equal-depth 403 positions reproduced and separate courtyard tie resolved according to report. No need to alter depth algorithm for camouflage. Archive source and checksum verified independently (106/106); GPU binaries and external maps not independently run or downloaded. Offline stylizer, limited MASK/double-sided branch and asset shortlist are proposed engineering decisions. No assurance of matching the art exactly. Full M6 visual acceptance and new courtyard visual approval remain open. Windows, Android and other GPU families still untested.
