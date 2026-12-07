# Integration outline, pinned to b1aab989a7ab9f0a10e3ac22931c18e323c09b95

Current `Textures::initialize` allocates an sRGB VkImage per Materials image, stages base RGBA, then uses vkCmdBlitImage to build mips and binds texture sets by texture ID. Materials can share images across different sampler and alpha policies. Preserve this ordinary path exactly by default. The standalone helper is not an engine patch.

## Restricted experimental policy

Implement explicit `--foliage-mips ordinary|coverage` (default ordinary), passed through main/Renderer and diagnostic harness to Textures initialization. Inspect actual API and add a defaulted policy argument so old tests stay on ordinary path. Select images used by MASK materials with factor exactly 1 and cutoff exactly .5, power-of-two axes, no incompatible use. Prefer separate independent sprig images for prototype instead of atlas cells to remove cross-cell bleed. Keep unrelated OPAQUE images unchanged. For image shared by OPAQUE and MASK or incompatible MASK cutoffs/factors, either explicitly reject candidate mode with a clear message before allocation or keep ordinary with explicit log and test; never silently overwrite shared image policy. Keep sampler settings and texture descriptor identities stable. Test default ordinary mode independently. Do not change cutoff/equality rules in shaders. Document that this is a restrictive opt-in research policy, not a new glTF extension.

## Upload outline (adapt to existing Buffer, RAII and failpoint conventions)

```cpp
// CPU-only helper from supplied coverage_mips.hpp, not a drop-in Vulkan patch.
// Preflight total chain bytes, image dimensions, all selected policies and
// temporary staging/CPU budget before allocating. Reuse existing budget rules.
const auto chain = foliage_mips::build({src.width, src.height, src.rgba}, remainingBudget);
std::vector<VkBufferImageCopy> regions;
VkDeviceSize offset = 0;
for (uint32_t level = 0; level < chain.levels.size(); ++level) {
    const auto& mip = chain.levels[level];
    VkBufferImageCopy region{};
    region.bufferOffset = offset; // RGBA8 sizes are multiples of 4
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1};
    region.imageExtent = {mip.width, mip.height, 1};
    regions.push_back(region);
    // Copy mip.rgba to the existing mapped, coherent-or-explicitly-flushed staging buffer at offset.
    offset += mip.rgba.size();
}
// Transition all mip subresources UNDEFINED -> TRANSFER_DST_OPTIMAL:
// TOP_OF_PIPE / 0 -> TRANSFER / TRANSFER_WRITE.
// vkCmdCopyBufferToImage(cmd, staging, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
//                       uint32_t(regions.size()), regions.data());
// Transition all levels TRANSFER_DST_OPTIMAL -> SHADER_READ_ONLY_OPTIMAL:
// TRANSFER / TRANSFER_WRITE -> FRAGMENT_SHADER / SHADER_READ.
// Keep current synchronization/queue ownership policy, wait for existing upload completion,
// then free staging. Bind the existing combined sampler to the full-level image view.
```

The code block omits actual staging allocation, barriers and cleanup intentionally; reuse the production implementation patterns. Do not skip ownership/failure tests. Do not change ordinary `vkCmdBlitImage` feature requirements gratuitously. `VK_FORMAT_R8G8B8A8_SRGB` sampling decodes RGB but not alpha; CPU filtering already converts RGB linear and encodes once. Base bytes must be identical. Both camera and shadow pass already bind the material texture descriptor, so no new shader cutoff or alpha push-constant is required. Both use the same mip image, but derivative footprints can differ. The reference helper assumes tightly packed power-of-two RGBA; odd/nonconforming sizes are not supported by it. Check device dimensions and limits; preflight *all* corrected mips, aggregate budgets and transient staging memory, not only each base image.

## Actual verification

Extend `tests/foliage_mips_gpu.cpp` or add a separate GPU test to upload real sprite candidates using production Textures policy. Read back all levels, compare expected RGBA bytes and alpha counts. Separate ordinary Vulkan blit reference from CPU unadjusted filtering; compare both on same base image. Test full sprite UV with implicit LOD at near/mid/far, several sample positions and phases, shadows at 512/1024, factor/cutoff and unsupported shared policy rejection/fallback. Capture camera motion, shadow motion and fringing. Require at least one meaningful mid/coarse (not 1x1) improvement with no serious visual regression before selecting coverage mode as experimental preferred for sprites. Do not make all-far coverage exact acceptance; record zero/all at quantized terminal levels and introduce proper geometry/LOD fallback later if necessary. Add failure points at new staging/chain/image creation stages, use existing validation and teardown checks, and measure actual memory, CPU initialization time and GPU timings. No per-frame regeneration or upload.
