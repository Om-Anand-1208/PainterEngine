# Review and handoff
HEAD 4a84308752a2cf83e5cfe8fc5d278ca6f6dc82ca verified. Read committed
M8C_R4_WATER_REPORT.md and M8C_R4_REPORT.md; inspected actual clear/windy
phone captures and earlier underwater screenshot, terrain generator,
water_interaction.hpp, main and Android launch/package integration.
Current R4 has 3 new water styles plus legacy, wind variants and four
bounded impact/stroke/wade ripples; droplets rejected and disabled. Phone
strength fixture .24/.72, mean calm-windy RGB delta 2.86, 60,348 changed
pixels. This is evidence of small visual variation, not fluid accuracy.
Latest installed APK hash reported dcd92a44329978a9c4d02397518562e6b5b25a6a8f6cb6b09befbc1635e8eaae.
No final full regression or current performance measurements. Earlier R4
Medium GPU median 41.926 ms and Low 30.666 ms, single runs on earlier APK
with different effects/scale. Don't extrapolate. User directed phone-only
testing and deferred 15-min runs; respect both.
Visual review: water/sky ahead of world; hard terrain-cell material borders,
smooth hills, repetitive foliage, sparse arches/underwater. Focus on
environment art, preserve water code and choices. Terrain blending is an
isolated candidate, not the final look.
The supplied offline converter and audit scripts were syntax-checked.
Numerical weight diagram generated; no final GLB conversion, production
renderer build or phone test performed here. No remote repo edits.
Private target images restored; exclude locally before staging.
## Commands
```
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M8C-R5-Art-Codex.zip
grep -qxF 'tasks/m8c_art_private/' .git/info/exclude || printf '\ntasks/m8c_art_private/\n' >> .git/info/exclude
codex "$(cat tasks/M8C_R5.md)"
```
Expected baseline 4a84308. If it moved, inspect and rebase work manually.
No changes to main. Do not stage private media or target board.
