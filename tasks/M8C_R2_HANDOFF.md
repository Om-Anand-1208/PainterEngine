# Handoff
Reviewed df67e4e and actual v2/v4/corner Vulkan screenshots. Real relief
exists but harsh jagged shadows, repeated motifs, dull palette and empty
composition persist. Current hero: 5832 tris/3 draws. Interleaved M05 Low
11.805/11.777 ms GPU medians, Medium 20.820/20.836 ms; scale AND clouds differ.
Render-return ~33.27 ms, not presentation FPS. 32–33 C, thermal status 0.
No phone lifecycle check on final build (disconnected). Don't repeat soak.
No exact linked-video review possible: inaccessible; see research.
New matched foliage GLBs: 160 cards/320 triangles/1 draw each, exact same
geometry and texture, only vertex normals differ. Not finished art. Five
Python tests passed. PCF and palette tests are CPU math only, not GPU proof.
Source patch generator hash checks production shader; not executed on full
checkout or GLSL compiled here. No Blender, Vulkan or Android verification
in this turn, no third-party downloads, no repo edits. Restored reference
files private; hashes in manifest. Use the actual art target board, not
the numerical swatch or prototype, as quality acceptance.
## Commands
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
unzip -n ~/Downloads/PainterEngine-M8C-R2-Codex.zip
grep -qxF 'tasks/m8c_art_private/' .git/info/exclude || printf '\ntasks/m8c_art_private/\n' >> .git/info/exclude
python3 tasks/m8c_r2_code/test_r2.py
python3 tasks/m8c_r2_code/foliage_normals.py --output /tmp/m8c-r2-foliage
python3 tasks/m8c_r2_code/prepare_shadow.py --repo . --output /tmp/m8c-r2-shadow.frag
codex "$(cat tasks/M8C_R2.md)"
```
If generator rejects source hash, manually review/rebase rather than bypass.
No new dependencies or automatic asset downloads. Read code and sources.
Do not stage private files.
