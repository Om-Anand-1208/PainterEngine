# Review and next steps
Verified HEAD 699bc4d406dfa71e0ab6cf2becb44f36a6acdcac and R5 report/source/capture.
R5 preserved geometry and water; 1024 atlas improves visible transition.
First phone launch failed because R5 absent from private asset staging, fixed
by REQUIRED list. Final APK 6b55433c0462e7d1663e6dd46901f31c2b2477c0fd4b7e090ef66c3707c83535.
Walkthrough passed at 32 C, thermal status 0. Closeups, perf, lifecycle,
full regression and art acceptance outstanding. Earlier R4 GPU Low 30.666 ms,
Medium 41.926 ms; historical, not R5, different effects and scale.
New add-on: seven draws, 10,013 tris, 58 temple collision boxes, 11 plant sites,
~1.17 MiB. Original R5 untouched. Offline asset generation validated finite
nondegenerate triangles and unit normals; deterministic rerun and synthetic
append preserved rotation and binary prefix. Actual R5 merge unexecuted
here, no native Vulkan or Android runtime test. No visual approval.
Placement study PNG is a schematic only, not rendered scene. Private target
board is restored. New art should be substantially refined by Codex.

## Execute
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M8C-R5-Continue-Codex.zip
grep -qxF 'tasks/m8c_art_private/' .git/info/exclude || printf '\ntasks/m8c_art_private/\n' >> .git/info/exclude
adb devices -l
codex "$(cat tasks/M8C_R5_CONTINUE.md)"
```
Review package source and original reference. Do not stage private images.
No new deps, no desktop runtime tests, no extended thermal test.
