#pragma once

#include "render/Vulkan.hpp"
#include <atomic>

class Window;

class Device {
public:
    Device() = default;
    ~Device();
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    void initialize(const Window& window, std::atomic_uint& validationErrors);

    VkInstance instance{};
    VkSurfaceKHR surface{};
    VkPhysicalDevice physical{};
    VkDevice logical{};
    VkFormat depthFormat{};
    uint32_t graphicsFamily{}, presentFamily{};
    VkQueue graphics{}, present{};
    bool presentFences{};
    bool displayTiming{};
    PFN_vkGetPastPresentationTimingGOOGLE getPastPresentationTiming{};

private:
    VkDebugUtilsMessengerEXT messenger_{};
};
