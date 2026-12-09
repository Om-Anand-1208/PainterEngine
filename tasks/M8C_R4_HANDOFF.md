# M8C-R4 handoff

## Review
Verified branch HEAD 8e362245b2abf3d3315b6d49b1467e82e17c0961 and read the full R3 report, generator, mobile controller, main integration and actual Intel and M05 screenshots. The sky is a clear improvement; too much mist, uniform forest ring, round mountains, abrupt elliptical pond edge, photographic plants and flat empty underwater basin still prevent art acceptance. Actual Jungle Discovery reference has dramatic layering, ornament, flowers, bright leaf highlights, deep shadows and turquoise water. Keep new larger jungle lake layout, not exact copy or isolated blockout.
R3: 38 x 38 m, 173 instances, 27 trees, 16 broadleaf plants, 13 unique meshes, 33,326 vertices and 59,760 unique indices. Intel texture allocation 46,897,360 bytes (~44.7 MiB), not Android allocation. GCC Debug and Release 73/73; Clang older 70/70 only, production lake GPU tests Intel and llvmpipe. Synthetic phone input passed entry/dive/up; physical new-build review pending. No valid new lake performance numbers, no 15-minute tests until user reinstates them. Reported APK hash in R3 report. Prior 30/60 cadence not lake performance proof.

## Change
Natural bank crossing water, no exposed plane edge; irregular radial profile and exact terrain-grid interpolation. Wading vs swimming, hysteresis, smooth camera target, shallow/bed clamp, reset. Lighter localized mist, approximate water depth palette, ripple normals, glints, underwater attenuation and caustics; still opaque, not real refraction or fluid physics. Bounded CPU splash particles. Clustered 27 trees and 48 understory placements as controls, not finished scene. Improve all asset artwork using established licensed resources and local art tools. Preserve old sky and scene. No new packages or third-party downloads. Actual reference included private.

## Local verification
Seven Python unittest cases passed (six profile/generator tests and one placement test); GCC optimized and Clang UBSan swim and splash tests passed. Calculated diagram `m8c_r4_evidence/shoreline-layout.png`, actual metadata `planting.json`. No full pinned-source transformation, production Vulkan build, GLSL compilation, GLB generation or Android run here. No claim of new artistic output or speedup. No repo writes. The source generator is a candidate and does not implement the art refinements; Codex must integrate and author assets. See integration.md and M8C_R4.md.

## Commands
```bash
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
git log -1 --oneline
unzip -n ~/Downloads/PainterEngine-M8C-R4-Jungle-Lake-Codex.zip
grep -qxF 'tasks/m8c_art_private/' .git/info/exclude || printf '\ntasks/m8c_art_private/\n' >> .git/info/exclude
python3 tasks/m8c_r4_code/test_profile.py
python3 tasks/m8c_r4_code/test_planting.py
g++ -std=c++20 -O2 -Wall -Wextra -Werror tasks/m8c_r4_code/test_swim.cpp -o /tmp/m8cr4-swim && /tmp/m8cr4-swim
g++ -std=c++20 -O2 -Wall -Wextra -Werror tasks/m8c_r4_code/test_splash.cpp -o /tmp/m8cr4-splash && /tmp/m8cr4-splash
python3 tasks/m8c_r4_code/prepare_r4.py --repo . --output /tmp/m8cr4-candidates
codex "$(cat tasks/M8C_R4.md)"
```
If HEAD or source hashes differ, inspect/rebase before integration. No blind patch application. The preview diagram is not an art target. Use private Jungle Discovery frame and actual unretouched engine renders for review. Run short controlled measurements only. Build and install final APK with authorization; publish report, not private media. Commit to current branch, no merge main.
