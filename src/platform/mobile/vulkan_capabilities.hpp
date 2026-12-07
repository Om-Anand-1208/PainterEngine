#pragma once
#include <vulkan/vulkan.h>
#include <ostream>
#include <initializer_list>
namespace painter::mobile {
// Call after successful physical-device selection. Report support, not
// enabled features. ASTC/ETC2 upload support is NOT implemented by this probe.
inline void logCapabilities(VkPhysicalDevice gpu,std::ostream& out) {
    VkPhysicalDeviceProperties p{};vkGetPhysicalDeviceProperties(gpu,&p);
    VkPhysicalDeviceFeatures f{};vkGetPhysicalDeviceFeatures(gpu,&f);
    VkPhysicalDeviceMemoryProperties m{};vkGetPhysicalDeviceMemoryProperties(gpu,&m);
    out<<"PAINTER_CAPS api="<<VK_VERSION_MAJOR(p.apiVersion)<<'.'<<VK_VERSION_MINOR(p.apiVersion)
       <<'.'<<VK_VERSION_PATCH(p.apiVersion)<<" vendor="<<p.vendorID<<" device="<<p.deviceID
       <<" driver="<<p.driverVersion<<" pushBytes="<<p.limits.maxPushConstantsSize
       <<" maxImage2D="<<p.limits.maxImageDimension2D
       <<" astcLdrSupported="<<f.textureCompressionASTC_LDR
       <<" etc2Supported="<<f.textureCompressionETC2
       <<" timestampPeriodNs="<<p.limits.timestampPeriod<<'\n';
    for(uint32_t i=0;i<m.memoryHeapCount;++i)
        out<<"PAINTER_HEAP index="<<i<<" bytes="<<m.memoryHeaps[i].size
           <<" deviceLocal="<<bool(m.memoryHeaps[i].flags&VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)<<'\n';
    for(auto format:{VK_FORMAT_R8G8B8A8_SRGB,VK_FORMAT_ASTC_6x6_SRGB_BLOCK,
                     VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK,VK_FORMAT_D32_SFLOAT,VK_FORMAT_D16_UNORM}) {
        VkFormatProperties fp{};vkGetPhysicalDeviceFormatProperties(gpu,format,&fp);
        auto flags=fp.optimalTilingFeatures;
        out<<"PAINTER_FORMAT id="<<format
           <<" sampled="<<bool(flags&VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)
           <<" linear="<<bool(flags&VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)
           <<" depth="<<bool(flags&VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
           <<" colour="<<bool(flags&VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT)
           <<" blitSrc="<<bool(flags&VK_FORMAT_FEATURE_BLIT_SRC_BIT)
           <<" blitDst="<<bool(flags&VK_FORMAT_FEATURE_BLIT_DST_BIT)<<'\n';
    }
}
}
