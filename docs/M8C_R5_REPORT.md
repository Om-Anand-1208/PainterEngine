# M8C-R5 — terrain comparison checkpoint (incomplete)

Baseline `4a84308`, branch `m7b-cutout-foliage`. The user's direction is to improve the environment around the existing water, with anime-painted mountains, varied jungle, a substantial ruined temple and a richer underwater scene. Preserve R4 water, the existing scenes, and the default launcher. Phone runtime testing only; no 15-minute test. User visual approval is pending.

## Stage A: preserve water

No water shader or interaction code was changed. R4 remains an explicit selectable scene. R5 is a separate terrain-only scene sharing the R4 scene handling and unchanged geometry/collision metadata. A phone walkthrough on R5 confirmed entry, impact event, wading, swimming, dive and resurfacing; rejected droplets remained disabled. It does not establish that all styles, gestures, quality changes or lifecycle cases pass on this new APK.

## Stage B: terrain blend candidate

Executed the supplied converter using the committed R4 GLB and a 1024² atlas, followed by its offline asset integrity audit. R4 SHA-256 `8e57a91fa7b4cad391a8244b3c0386d9cc3f5008893dd3228cdbef163637361f`; R5 SHA-256 `7f8b3e29bb67348546d6cd9b1ad73f5180e64c52b625fd226baadd31babdc726`. Audit reported unchanged geometry, indices, nodes and original binary prefix, with three new UV mappings sharing one atlas. The source textures and factors are baked in linear light into sRGB RGB PNG; no private reference pixels are used. The source artist assets retain their existing provenance.

The importer reads only referenced materials and images, caching image references; Vulkan uploads decoded material images, rather than every embedded GLB image. The converter retains the original image bytes and original material records, but some of those images can remain referenced by other scene meshes. Actual per-image allocation and GPU memory changes have not been measured. A 1024² RGBA8 texture and complete mip chain is about 5.33 MiB before allocation alignment; that is a calculation, not a device measurement. This single atlas covers 38 m and is a bounded study; close-up detail and future world-scale texture tiling remain unverified.

The matched Galaxy M05 captures used the same scene geometry, camera, Medium quality, clear water, breeze and fixed phase. [R4 screenshot](evidence/m8cr5/terrain-r4/clear.png), [R5 screenshot](evidence/m8cr5/terrain-r5-retry/clear.png), and [labeled comparison](evidence/m8cr5/terrain-comparison.png). Both were captured from the same spawn under matched settings, but the R4 control used the first build and R5 used the rebuilt APK after the staging fix. The shoreline transition appears smoother in this view; texture detail, seams, 3× zoom, grazing and movement still need inspection. This is not approval of the environment or a claim that the jagged physical shoreline is fixed.

The first R5 APK included the GLB in its archive but did not stage it to private app storage. The phone logged `File missing or exceeds 64 MiB` and the [first capture failed](evidence/m8cr5/terrain-r5/result.json). Adding the R5 GLB to `PainterAssets.REQUIRED`, rebuilding and reinstalling fixed that launch in the [retry](evidence/m8cr5/terrain-r5-retry/result.json). The [walkthrough](evidence/m8cr5/r5-walk/result.json) passed with battery 32°C and thermal status 0 at both checks. The final APK SHA-256 `6b55433c0462e7d1663e6dd46901f31c2b2477c0fd4b7e090ef66c3707c83535` matched the installed APK and the copy in `~/Downloads/PainterEngine-Mobile-Explore-debug.apk`.

## Stages C and D: outstanding

The separate environment art candidate has **not** been authored. Layered cliffs, distinct vegetation species, the collapsed temple, underwater scenery and the matched lighting studies remain to do. Close and zoomed views, other camera angles, all water/wind combinations, quality switching in water, physical controls, Home/return, rotated orientations, actual upload allocations and short Low/Medium timing measurements have not been verified for R5. No full regression suite, desktop engine runtime tests or extended thermal run were performed. The current terrain screenshots do not show an artistically complete scene and do not confer user approval.

The private board and jungle reference were inspected locally for art direction and excluded from Git and APK. The 1024 atlas derives from existing scene materials. No third-party assets or packages were downloaded. No M8D work or merge to main.
