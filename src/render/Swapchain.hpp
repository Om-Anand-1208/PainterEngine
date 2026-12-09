#pragma once

#include "render/Depth.hpp"
#include "render/Pipeline.hpp"
#include "render/quality/quality.hpp"
#include "render/quality/scaled_target.hpp"
#include "render/quality/composite_pipeline.hpp"

class Swapchain {
public:
    explicit Swapchain(const Device& device) : device_(device), format_(VK_FORMAT_UNDEFINED) {}
    ~Swapchain();
    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;

    VkExtent2D extent() const { return extent_; }
    uint64_t generation() const { return generation_; }
    VkSurfaceTransformFlagBitsKHR transform() const { return transform_; }
    bool initialize(VkExtent2D pixels, VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout, const std::filesystem::path& shaderDir, bool lighting = false, VkDescriptorSetLayout shadowLayout = VK_NULL_HANDLE, bool painterly = false, bool hybrid = false, bool environment = false, bool hud = false, unsigned scale = 100, bool forceComposite = false, bool softShadow = false, bool animeTone = false, bool paintedSky = false);
    void record(VkCommandBuffer cmd, uint32_t index, const SceneDraw& draw, size_t slot = 0, VkQueryPool query = VK_NULL_HANDLE, uint32_t queryBase = 0) const;
    VkExtent2D sceneExtent() const { return resources_ ? resources_->sceneExtent_ : VkExtent2D{}; }
    unsigned effectiveScale() const { return resources_ ? resources_->effectiveScale_ : 100; }
    VkDeviceSize lastPeakRenderBytes() const { return lastPeakRenderBytes_; }
    bool compositeEnabled() const { return resources_ && resources_->composite_ != nullptr; }
    // Caller must drain graphics before committing. Does not recreate WSI.
    void reconfigure(VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout,
        const std::filesystem::path& shaderDir, bool lighting, VkDescriptorSetLayout shadowLayout,
        bool painterly, bool hybrid, bool environment, bool hud, unsigned scale, bool forceComposite, bool softShadow = false, bool animeTone = false, bool paintedSky = false);
    double displayHz() const { return displayHz_; }
    void resetDisplayTiming() { displayCutoff_=presentId_;lastDisplayId_=0;lastDisplayNs_=0;displayHz_=-1;displayIntervals_.clear(); }
    VkSemaphore renderFinished(uint32_t index) const { return images_[index].finished; }
    VkResult present(uint32_t index);
    void waitForPresents();
#ifdef PAINTER_TESTS
    bool supportsReadback() const { return readbackSupported_; }
    void copyForReadback(VkCommandBuffer cmd,uint32_t index,VkBuffer buffer) const;
#endif
    VkSwapchainKHR handle() const { return chain_; }

private:
    struct Target {
#ifdef PAINTER_TESTS
        VkImage image{};
#endif
        VkImageView view{};
        VkSemaphore finished{};
        VkFence presentFence{};
        bool pending{};
    };
    const Device& device_;
    VkFormat format_;
#ifdef PAINTER_TESTS
    bool readbackSupported_{};
#endif
    VkSwapchainKHR chain_{};
    uint64_t generation_{};
    VkExtent2D extent_{};
    VkSurfaceTransformFlagBitsKHR transform_{VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR};
    std::vector<Target> images_;
    VkDeviceSize lastPeakRenderBytes_{};
    struct RenderResources {
        struct FrameTarget { DepthAttachment depth; VkFramebuffer framebuffer{}; };
        const Device& device_;
        Pipeline pipeline_;
        std::vector<FrameTarget> targets;
        explicit RenderResources(const Device& d):device_(d),pipeline_(d.logical){}
        ~RenderResources();
        VkDeviceSize allocationBytes() const;
        VkExtent2D sceneExtent_{};
        unsigned effectiveScale_{100};
        VkRenderPass outputPass_{};
        std::unique_ptr<painter::quality::Composite> composite_;
        std::unique_ptr<painter::explore::HudPipeline> outputHud_;
        std::array<std::unique_ptr<painter::quality::Target>,2> scaledTargets_{};
    };
    std::unique_ptr<RenderResources> resources_;
    uint32_t presentId_{};
    uint32_t displayCutoff_{};
    uint32_t lastDisplayId_{};
    uint64_t lastDisplayNs_{};
    double displayHz_{-1};
    std::vector<double> displayIntervals_;
    void collectDisplayTiming();
};
