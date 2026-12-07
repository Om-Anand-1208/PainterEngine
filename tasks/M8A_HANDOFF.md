# PainterEngine — v6 review and M8A handoff

## Decision
M7B remains experimental, not visually accepted. At `24aea2b` the final v6 captures show fuller but imperfect vegetation; bark joins/collars not welded, stone flat, the courtyard empty beyond its platform, dark hard shadows and a uniform grey-blue background. Move to bounded environmental rendering, not an endless seventh tree-only iteration. This is a proposed scope change, not a claim of user approval or a merge. Preserve branch and all historical assets. Ordinary mipmaps stay default; coverage opt-in. No new packages. GPT-6.1 Terra Extra High is the user's reported Codex configuration: give it autonomy to implement complete checkpoints and debug rather than stop at preparation.

## Reported actual GPU baseline
50/50 each GCC Debug/Release and Clang Debug; 25/25 llvmpipe Vulkan subset, 25/25 CPU sanitizer. Actual median visible foliage pixels across 24 matched 320x180 views: v5 827; v6 2491 (3.01x); triangle count 5676 to 6320 (+11.35%). 240 pose median full MAE .006761 ordinary, .006446 coverage; support .139319/.131883, soft IoU .843030/.851752, area bias -4.50%/-2.88%. At 1024 light-space coverage lowers aggregate bias but marginally increases full pixel error. No universal mip superiority. Existing host Wayland/XWayland passed, nested-XWayland failed window creation. Report: https://github.com/Om-Anand-1208/PainterEngine/blob/24aea2b8e6649640b69eb7ca739fbee12ec6440f/docs/M7B_V6_REPORT.md

## Supplied actual local experiment
The source was reviewed through GitHub, not cloned. Local sandbox lacks SDL3/Vulkan development headers and GLSL compiler. No engine run. Python code composes actual GLB from prior supplied v6 control (not final branch asset) plus bounded terrain. Test verifies original decoded positions, indices, normals, UV, materials and translations in narrow reader. 4225 vertices/8192 triangles. New ground texture and scene generated deterministically, source hash in metrics. C++ standalone CPU fog/tail tests GCC and Clang sanitizer pass, shader patch synthetic test passes. First fog preview too strong, revised default .035/m with start 5 m, sky horizon (.38,.48,.54) linear. Both CPU comparison renders use same geometry and produce 148388 visible pixels, no mips/shadows/culling, not engine screenshots. Preview still has finite horizon and repeated texture; no visual acceptance. See [comparison](m8a_evidence/preview/comparison.png), [ground](m8a_evidence/generated/ground.png), [local validation](m8a_evidence/LOCAL_VALIDATION.md).

## Architecture
Terrain authoring -> GLB static importer -> existing mesh and materials -> existing shadow pass (bounded fit comparison) -> main render pass sky triangle then geometry -> fog after linear lighting -> sRGB framebuffer. No new fullscreen postprocess image. FrameUniform 176 byte prefix unchanged; appended 128 byte tail (304 total); sky has one camera descriptor and no pushes. Existing object/art/mask 128 bytes untouched. No depth write for sky, diagnostics unchanged. Local shadow fit must not silently affect existing assets; terrain expands fitted sphere if included. See [integration guide](m8a_code/INTEGRATION.md). This is approximate analytic sky and distance fog, not volumetric or physically based scattering.

## Commands
```
cd "$HOME/Projects/Game Project/PainterEngine-Starter/engine-starter"
git status --short
git fetch origin
git switch m7b-cutout-foliage
git pull --ff-only origin m7b-cutout-foliage
unzip -n ~/Downloads/PainterEngine-M8A-Environment-Codex.zip
cmake --build build/debug
SDL_VIDEO_DRIVER=wayland VK_LAYER_VALIDATE_SYNC=1 ctest --test-dir build/debug --output-on-failure
python3 tasks/m8a_code/test_terrain.py assets/demo/m7b-foliage-v6/v6-courtyard.glb
python3 tasks/m8a_code/terrain.py --courtyard assets/demo/m7b-foliage-v6/v6-courtyard.glb --output /tmp/painter-m8a-final
codex "$(cat tasks/M8A.md)"
```
Confirm canonical asset name with manifest if needed. Proposed future launch `./build/debug/painter_engine --asset assets/demo/m8a/valley-courtyard.glb --lighting shadow --art standard --environment daylight --courtyard-view eye`; new flags not currently available. No merging main, no M8B. No remote changes were performed by ChatGPT. Review actual implementation report and source after push.
