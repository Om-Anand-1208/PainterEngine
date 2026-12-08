#include "render/Depth.hpp"
#include "render/Buffer.hpp"
#include "render/quality/scaled_target.hpp"

VkFormat selectDepthFormat(VkPhysicalDevice gpu) {
    for (auto format : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D16_UNORM}) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(gpu, format, &props);
        if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) return format;
    }
    return VK_FORMAT_UNDEFINED;
}

VkFormat selectShadowFormat(VkPhysicalDevice gpu, uint32_t size) {
    if (size != 512 && size != 1024 && size != 2048) return VK_FORMAT_UNDEFINED;
    for (auto format : {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D16_UNORM}) {
        VkFormatProperties features{};
        vkGetPhysicalDeviceFormatProperties(gpu, format, &features);
        constexpr VkFormatFeatureFlags required = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
        if ((features.optimalTilingFeatures & required) != required) continue;
        VkImageFormatProperties limits{};
        auto result = vkGetPhysicalDeviceImageFormatProperties(gpu, format, VK_IMAGE_TYPE_2D,
            VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            0, &limits);
        if (result == VK_SUCCESS && size <= limits.maxExtent.width && size <= limits.maxExtent.height
            && limits.maxMipLevels >= 1 && limits.maxArrayLayers >= 1 && (limits.sampleCounts & VK_SAMPLE_COUNT_1_BIT)) return format;
    }
    return VK_FORMAT_UNDEFINED;
}

void DepthAttachment::create(const Device& device, VkExtent2D extent, VkFormat format) {
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = format;
    info.extent = {extent.width, extent.height, 1};
    info.mipLevels = info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    check(vkCreateImage(device.logical, &info, nullptr, &image), "create depth image");
    painter::quality::failStep();

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(device.logical, image, &req);
    bytes=req.size;
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    try { alloc.memoryTypeIndex = memoryType(device, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); }
    catch(const std::runtime_error& e) { throw painter::quality::QualityUnavailable(e.what()); }
    check(vkAllocateMemory(device.logical, &alloc, nullptr, &memory), "allocate depth memory");
    painter::quality::failStep();
    check(vkBindImageMemory(device.logical, image, memory, 0), "bind depth image");
    painter::quality::failStep();
    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = format;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1};
    check(vkCreateImageView(device.logical, &viewInfo, nullptr, &view), "create depth view");
    painter::quality::failStep();
}

void DepthAttachment::destroy(VkDevice device) {
    vkDestroyImageView(device, view, nullptr);
    vkDestroyImage(device, image, nullptr);
    vkFreeMemory(device, memory, nullptr);
    view={};image={};memory={};bytes=0;
}
