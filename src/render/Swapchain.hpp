#pragma once

#include "render/Depth.hpp"
#include "render/Pipeline.hpp"
#include "render/quality/quality.hpp"
#include "render/quality/scaled_target.hpp"
#include "render/quality/composite_pipeline.hpp"

class Swapchain {
public:
    explicit Swapchain(const Device& device) : device_(device), pipeline_(device.logical) {}
    ~Swapchain();
    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;

    VkExtent2D extent() const { return extent_; }
    VkSurfaceTransformFlagBitsKHR transform() const { return transform_; }
    bool initialize(VkExtent2D pixels, VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout, const std::filesystem::path& shaderDir, bool lighting = false, VkDescriptorSetLayout shadowLayout = VK_NULL_HANDLE, bool painterly = false, bool hybrid = false, bool environment = false, bool hud = false, unsigned scale = 100, bool forceComposite = false);
    void record(VkCommandBuffer cmd, uint32_t index, const SceneDraw& draw, size_t slot = 0, VkQueryPool query = VK_NULL_HANDLE, uint32_t queryBase = 0) const;
    VkExtent2D sceneExtent() const { return sceneExtent_; }
    unsigned effectiveScale() const { return effectiveScale_; }
    bool compositeEnabled() const { return composite_ != nullptr; }
    double displayHz() const { return displayHz_; }
    void resetDisplayTiming() { displayCutoff_=presentId_;lastDisplayId_=0;lastDisplayNs_=0;displayHz_=-1;displayIntervals_.clear(); }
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
    VkExtent2D sceneExtent_{};
    unsigned effectiveScale_{100};
    VkRenderPass outputPass_{};
    std::unique_ptr<painter::quality::Composite> composite_;
    std::unique_ptr<painter::explore::HudPipeline> outputHud_;
    std::array<std::unique_ptr<painter::quality::Target>,2> scaledTargets_{};
    uint32_t presentId_{};
    uint32_t displayCutoff_{};
    uint32_t lastDisplayId_{};
    uint64_t lastDisplayNs_{};
    double displayHz_{-1};
    std::vector<double> displayIntervals_;
    void collectDisplayTiming();
};
