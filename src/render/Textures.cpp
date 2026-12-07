#include "render/Textures.hpp"
#include "render/CoverageMips.hpp"
#include <algorithm>
#include <iostream>

namespace {
VkSamplerAddressMode wrap(int mode) {
    if (mode == 33071) return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (mode == 33648) return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
}
VkFilter filter(bool linear) { return linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST; }
}

void Textures::initialize(const Materials& materials, VkCommandPool pool, bool coverageMips) {
    // Shared images remain ordinary when any material has an incompatible policy.
    std::vector<bool> eligible(materials.imageCount(), false), incompatible(materials.imageCount(), false);
    if (coverageMips) for (size_t i=0; i<materials.materialCount(); ++i) {
        const auto& m=materials.material(static_cast<MaterialId>(i));
        const auto id=materials.texture(m.texture).image;
        if (m.alphaMode==AlphaMode::Mask && m.alphaCutoff==0.5f && m.factor[3]==1.0f) eligible[id]=true;
        else incompatible[id]=true;
    }
    if (coverageMips) for (size_t i=0;i<eligible.size();++i) {
        const auto& src=materials.image(static_cast<uint32_t>(i));
        if (eligible[i] && (incompatible[i] || !foliage_mips::power2(src.width) || !foliage_mips::power2(src.height))) {
            std::cout << "Coverage mips: image " << i << " uses ordinary mips (shared policy or dimensions)\n";
            eligible[i]=false;
        }
    }
    VkPhysicalDeviceProperties limits{};
    vkGetPhysicalDeviceProperties(device_.physical,&limits);
    for (size_t i=0;i<materials.imageCount();++i) {
        const auto& src=materials.image(static_cast<uint32_t>(i));
        if (src.width>limits.limits.maxImageDimension2D || src.height>limits.limits.maxImageDimension2D)
            throw std::runtime_error("Texture exceeds device dimension limit");
        if (eligible[i]) {
            size_t bytes=0;uint32_t w=src.width,h=src.height;
            for (;;) { bytes+=size_t(w)*h*4; if (w==1 && h==1) break; w=std::max(1u,w/2);h=std::max(1u,h/2); }
            if (bytes>64u*1024u*1024u) throw std::runtime_error("Coverage mip chain exceeds 64 MiB transient budget");
        }
    }
    VkFormatProperties properties;
    vkGetPhysicalDeviceFormatProperties(device_.physical, VK_FORMAT_R8G8B8A8_SRGB, &properties);
    const VkFormatFeatureFlags required = VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT
        | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT | VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT;
    if ((properties.optimalTilingFeatures & required) != required)
        throw std::runtime_error("sRGB texture mipmap blits are unsupported on this device");
    VkDescriptorSetLayoutBinding binding{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layout.bindingCount = 1;
    layout.pBindings = &binding;
    check(vkCreateDescriptorSetLayout(device_.logical, &layout, nullptr, &layout_), "create texture layout");
    diagnosticStep();
    VkDescriptorPoolSize count{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, static_cast<uint32_t>(materials.textureCount())};
    VkDescriptorPoolCreateInfo descriptors{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    descriptors.maxSets = count.descriptorCount;
    descriptors.poolSizeCount = 1;
    descriptors.pPoolSizes = &count;
    check(vkCreateDescriptorPool(device_.logical, &descriptors, nullptr, &descriptorPool_), "create texture descriptors");
    diagnosticStep();
    VkDeviceSize imageAllocationBytes=0;
    images_.resize(materials.imageCount());
    for (size_t i = 0; i < images_.size(); ++i) {
        const auto& source = materials.image(i);
        auto& image = images_[i];
        auto dimension = std::max(source.width, source.height);
        image.levels = 1;
        while (dimension > 1) { dimension /= 2; ++image.levels; }
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = VK_FORMAT_R8G8B8A8_SRGB;
        info.extent = {source.width, source.height, 1};
        info.mipLevels = image.levels;
        info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.tiling = VK_IMAGE_TILING_OPTIMAL;
        info.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateImage(device_.logical, &info, nullptr, &image.image), "create texture image");
        diagnosticStep();
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device_.logical, image.image, &req);
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize = req.size;
        imageAllocationBytes += req.size;
        alloc.memoryTypeIndex = memoryType(device_, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        check(vkAllocateMemory(device_.logical, &alloc, nullptr, &image.memory), "allocate texture image");
        diagnosticStep();
        check(vkBindImageMemory(device_.logical, image.image, image.memory, 0), "bind texture image");
        diagnosticStep();
        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = image.image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = info.format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, image.levels, 0, 1};
        check(vkCreateImageView(device_.logical, &view, nullptr, &image.view), "create texture view");
        diagnosticStep();
        foliage_mips::Chain chain;
        if (eligible[i]) {
            diagnosticStep();
            // Bound the entire corrected chain; raw scratch and staging remain additional transient memory.
            chain=foliage_mips::build({source.width,source.height,source.rgba},64u*1024u*1024u);
            diagnosticStep();
            std::cout << "Coverage mips: image " << i << ", logical bytes " << chain.logicalBytes << "\n";
        }
        Buffer staging;
        staging.create(device_, eligible[i] ? chain.logicalBytes : source.rgba.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        diagnosticStep();
        std::vector<VkBufferImageCopy> regions;
        if (eligible[i]) {
            VkDeviceSize offset=0;
            for (uint32_t level=0;level<chain.levels.size();++level) {
                const auto& mip=chain.levels[level];
                staging.write(std::as_bytes(std::span(mip.rgba)),offset);
                VkBufferImageCopy copy{};copy.bufferOffset=offset;
                copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,level,0,1};copy.imageExtent={mip.width,mip.height,1};
                regions.push_back(copy);offset+=mip.rgba.size();
            }
        } else staging.write(std::as_bytes(std::span(source.rgba)));
        VkCommandBufferAllocateInfo commands{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        commands.commandPool = pool;
        commands.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commands.commandBufferCount = 1;
        VkCommandBuffer cmd{};
        check(vkAllocateCommandBuffers(device_.logical, &commands, &cmd), "allocate texture upload");
        diagnosticStep();
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd, &begin), "begin texture upload");
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.image = image.image;
        barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, image.levels, 0, 1};
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,nullptr,0,nullptr,1,&barrier);
        if (eligible[i]) {
            vkCmdCopyBufferToImage(cmd,staging.handle(),image.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,static_cast<uint32_t>(regions.size()),regions.data());
            barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;barrier.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        } else {
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = info.extent;
        vkCmdCopyBufferToImage(cmd, staging.handle(), image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
        int32_t width = source.width, height = source.height;
        for (uint32_t level = 1; level < image.levels; ++level) {
            barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, level-1, 1, 0, 1};
            barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0,0,nullptr,0,nullptr,1,&barrier);
            int32_t nextWidth = std::max(1, width/2), nextHeight = std::max(1, height/2);
            VkImageBlit blit{};
            blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level-1, 0, 1};
            blit.srcOffsets[1] = {width,height,1};
            blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1};
            blit.dstOffsets[1] = {nextWidth,nextHeight,1};
            vkCmdBlitImage(cmd,image.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                image.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&blit,VK_FILTER_LINEAR);
            barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
            width = nextWidth; height = nextHeight;
        }
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, image.levels-1, 1, 0, 1};
        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        }
        check(vkEndCommandBuffer(cmd), "end texture upload");
        diagnosticStep();
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1; submit.pCommandBuffers = &cmd;
        check(vkQueueSubmit(device_.graphics,1,&submit,VK_NULL_HANDLE), "submit texture upload");
        check(vkQueueWaitIdle(device_.graphics), "complete texture upload");
        diagnosticStep();
        ++imageUploads_;
        vkFreeCommandBuffers(device_.logical,pool,1,&cmd);
    }
    textures_.resize(materials.textureCount());
    for (size_t i = 0; i < textures_.size(); ++i) {
        const auto& source = materials.texture(i);
        auto& texture = textures_[i];
        VkSamplerCreateInfo sampler{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        sampler.magFilter = filter(source.sampler.magFilter == 9729);
        sampler.minFilter = filter(source.sampler.minFilter == 9729 || source.sampler.minFilter == 9985 || source.sampler.minFilter == 9987);
        sampler.mipmapMode = (source.sampler.minFilter == 9986 || source.sampler.minFilter == 9987)
            ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
        sampler.addressModeU = wrap(source.sampler.wrapS);
        sampler.addressModeV = wrap(source.sampler.wrapT);
        sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sampler.maxLod = source.sampler.minFilter == 9728 || source.sampler.minFilter == 9729 ? 0.25f : VK_LOD_CLAMP_NONE;
        auto found = std::find(samplerKeys_.begin(), samplerKeys_.end(), source.sampler);
        if (found == samplerKeys_.end()) {
            samplerKeys_.push_back(source.sampler);
            samplers_.push_back(VK_NULL_HANDLE);
            check(vkCreateSampler(device_.logical,&sampler,nullptr,&samplers_.back()), "create sampler");
            diagnosticStep();
            texture.sampler = samplers_.back();
        } else {
            texture.sampler = samplers_.at(static_cast<size_t>(found - samplerKeys_.begin()));
        }
        VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        alloc.descriptorPool = descriptorPool_; alloc.descriptorSetCount = 1; alloc.pSetLayouts = &layout_;
        check(vkAllocateDescriptorSets(device_.logical,&alloc,&texture.set), "allocate texture set");
        diagnosticStep();
        ++descriptorAllocations_;
        VkDescriptorImageInfo image{texture.sampler,images_.at(source.image).view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = texture.set; write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; write.pImageInfo = &image;
        vkUpdateDescriptorSets(device_.logical,1,&write,0,nullptr);
        ++descriptorUpdates_;
    }
    for (size_t i = 0; i < materials.materialCount(); ++i) {
        materials_.push_back(materials.material(static_cast<MaterialId>(i)));
        materialTextures_.push_back(materials_.back().texture);
    }
    std::cout << "Texture image allocation bytes: " << imageAllocationBytes << "\n";
    std::cout << "Materials: " << materialTextures_.size() << "\n";
    std::cout << "Textures: " << images_.size() << " images, " << textures_.size() << " texture combinations, " << samplers_.size() << " samplers\n";
}

Textures::~Textures() {
    if (layout_) std::cout << "Texture lifetime totals: " << imageUploads_ << " image uploads, "
                           << descriptorAllocations_ << " descriptor allocations, "
                           << descriptorUpdates_ << " descriptor updates\n";
    vkDestroyDescriptorPool(device_.logical, descriptorPool_, nullptr);
    for (auto sampler : samplers_) vkDestroySampler(device_.logical, sampler, nullptr);
    for (const auto& image : images_) {
        vkDestroyImageView(device_.logical,image.view,nullptr);
        vkDestroyImage(device_.logical,image.image,nullptr);
        vkFreeMemory(device_.logical,image.memory,nullptr);
    }
    vkDestroyDescriptorSetLayout(device_.logical,layout_,nullptr);
}
