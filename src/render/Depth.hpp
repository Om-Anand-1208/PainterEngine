#pragma once
#include "render/Device.hpp"

VkFormat selectDepthFormat(VkPhysicalDevice gpu);
VkFormat selectShadowFormat(VkPhysicalDevice gpu, uint32_t size);

// Owned by the corresponding swapchain target, including during partial creation.
struct DepthAttachment {
    void create(const Device& device, VkExtent2D extent, VkFormat format);
    void destroy(VkDevice device);
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
    VkDeviceSize bytes{};
};
