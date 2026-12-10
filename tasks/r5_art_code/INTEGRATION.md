# Integration notes
The R5 base GLB SHA is pinned in compose.py. From repo root:
```bash
python3 tasks/r5_art_code/generate_art.py --output /tmp/r5-art-generated
python3 tasks/r5_art_code/compose.py --base assets/demo/m8c-r5/jungle-lake-r5.glb --addon /tmp/r5-art-generated/r5-art-addon.glb --output assets/demo/m8c-r5/jungle-lake-r5-art.glb
```
Do not overwrite an existing candidate; choose new path or move it explicitly.
The generated r5_art_obstacles.hpp includes walk_ground.hpp and extends
jungleR4Obstacles(). Install only after geometry/collision review. Add include
to main.cpp and choose jungleR5ArtObstacles() solely for new filename.
Merge/compact the 58 conservative temple boxes if appropriate; don't block
central corridor or use decorative leaf collision. Need ensure no terrain
or tree intersection, foundation elevation differences and all cliff bounds.
R4 family function currently matches jungle-lake-r4.glb and jungle-lake-r5.glb;
add jungle-lake-r5-art.glb. It controls water/interaction/sky semantics.
Android PainterActivity.java add accepted painter_scene jungle-r5-art, include
in r4family and map exact filename before R5 branch. scripts/package-android.sh
include new scenes/jungle-lake-r5-art.glb; PainterAssets.REQUIRED same exact
entry. Audit other allowlists, tools/mobile scripts and APK size.
The old R5 failed because APK packaging alone didn't stage the asset.
No unsupported glTF extension. The 64 MiB source cap is explicit in composer.
No third-party code copied; reused existing project exporter and lake profile.
Supplied cliff, plant and stone assets are unapproved controls. No engine or
phone render produced in assistant environment. Offline geometry generation
and synthetic merge validation only. Existing private reference images
restored from last package; local .git/info/exclude and explicit git staging.
