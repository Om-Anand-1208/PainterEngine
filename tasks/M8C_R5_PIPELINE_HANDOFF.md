# R5 Ultra review / next step
Branch verified 6cfe2d4d9478d4ac49dcc4cec6f3281106a72c56. Earlier bd0e9de
implements the scene; 6cfe2d4 documents 19 Ultra captures of that APK.
Read the reports and inspected actual spawn, underwater and foliage captures.
Ultra is 100% internal resolution / 2048 shadow map, 30 FPS cap. The
cropped captures retain HUD and are representative 1x views, not all 19
individually inspected. Low GPU median/p95 31.13/32.56 ms; Medium
44.39/50.69 ms (300-frame samples, not measured presentation FPS).
Performance is a growing issue. Improve quality by replacing, not piling up.
Current seven add-on meshes have 13,086 triangles and 127 collision boxes;
the whole scene is larger. Supplied previous add-on control (10,013 tris)
is historical, not the committed refined art asset.
Root asset defect in current generator: solid 8x8 foliage material and
per-triangle UV resets. New leaf mesh uses shared vertices, continuous UVs,
smooth normals and a paint-pattern texture control. Four unit tests passed
(including geometry, determinism, per-mesh texture replacement and audit).
Leaf control GLB 960 tris/675 vertices/3 draws; not integrated. New leaf
topology has 2x triangle cost vs current leaf at same longitudinal segments.
The PNG is a 2D texture swatch, NOT a Vulkan render. No Blender available
here; full scene GLB not fetched, no Android or desktop engine runtime run.
No external asset download or repo edits. Private frames restored locally.

## Commands
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M8C-R5-Authored-Art-Codex.zip
grep -qxF 'tasks/m8c_art_private/' .git/info/exclude || printf '\ntasks/m8c_art_private/\n' >> .git/info/exclude
python3 tasks/r5_pipeline_code/test_pipeline.py
python3 tasks/r5_pipeline_code/leaf_surface.py --output /tmp/r5-leaf-control
codex "$(cat tasks/M8C_R5_PIPELINE.md)"
```
No automatic third-party downloads or new packages. Check staged filenames
and APK contents for private media. Read exact repo code and preserve old
controls. For the actual candidate use the audit tool on before/after GLB.
No 15-minute or desktop runtime tests.
