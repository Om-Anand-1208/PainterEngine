#pragma once

#include "render/Depth.hpp"
#include "render/Pipeline.hpp"

class Swapchain {
public:
    explicit Swapchain(const Device& device) : device_(device), pipeline_(device.logical) {}
    ~Swapchain();
    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;

    VkExtent2D extent() const { return extent_; }
    VkSurfaceTransformFlagBitsKHR transform() const { return transform_; }
    bool initialize(VkExtent2D pixels, VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout, const std::filesystem::path& shaderDir, bool lighting = false, VkDescriptorSetLayout shadowLayout = VK_NULL_HANDLE, bool painterly = false, bool hybrid = false, bool environment = false, bool hud = false);
    void record(VkCommandBuffer cmd, uint32_t index, const SceneDraw& draw) const;
    VkSemaphore renderFinished(uint32_t index) const { return images_[index].finished; }
    VkResult present(uint32_t index);
    void waitForPresents();
    VkSwapchainKHR handle() const { return chain_; }

private:
    struct Target {
        VkImageView view{};
        DepthAttachment depth;
        VkFramebuffer framebuffer{};
        VkSemaphore finished{};
        VkFence presentFence{};
        bool pending{};
    };
    const Device& device_;
    Pipeline pipeline_;
    VkSwapchainKHR chain_{};
    VkExtent2D extent_{};
    VkSurfaceTransformFlagBitsKHR transform_{VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR};
    std::vector<Target> images_;
};
