#pragma once

#include "render/Swapchain.hpp"
#include "scene/Camera.hpp"
#include "scene/Lighting.hpp"
#include "render/ShadowPass.hpp"
#include <array>
#include <memory>

class Renderer {
public:
    Renderer(const Device& device, std::filesystem::path shaderDir)
        : device_(device), shaderDir_(std::move(shaderDir)), textures_(device) {}
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void initialize(const MeshRegistry& registry, const Materials& materials, bool lighting = false, LightConfig light = {}, uint32_t shadowSize = 0, bool benchmark = false, bool painterly = false, bool hybrid = false, bool coverageMips = false, m8a::Config environment = {}, std::span<const DrawItem> shadowFitItems = {}, bool hud = false);
    bool draw(VkExtent2D pixels, bool resized, const Camera& camera, std::span<const DrawItem> items, std::span<const painter::explore::HudVertex> hud = {});
    int surfaceRotation() const { if (!swapchain_) return 0; auto t=swapchain_->transform(); return t==VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR ? 90 : t==VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR ? 180 : t==VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR ? 270 : 0; }
    void setEffects(m8b::Effects e) { effects_=m8b::validated(e); }
    void waitIdle();
    void reportTimings();

private:
    struct Frame {
        VkCommandBuffer cmd{};
        VkSemaphore acquired{};
        VkFence submitted{};
        Buffer cameraBuffer;
        Buffer hudBuffer;
        VkDescriptorSet cameraSet{};
        bool timestampPending{};
    };
    const Device& device_;
    std::filesystem::path shaderDir_;
    std::unique_ptr<Swapchain> swapchain_;
    std::unique_ptr<ShadowPass> shadow_;
    const MeshRegistry* registry_{};
    VkCommandPool pool_{};
    MeshBuffers meshes_;
    Textures textures_;
    VkDescriptorSetLayout cameraLayout_{};
    VkDescriptorPool descriptorPool_{};
    std::array<Frame, 2> frames_{};
    size_t nextFrame_{};
    bool recreate_{true};
    bool lighting_{};
    bool painterly_{};
    bool hybrid_{};
    bool hud_{};
    LightConfig light_{};
    m8a::Config environment_{};
    m8b::Effects effects_{};
    std::vector<DrawItem> shadowFitItems_;
    VkQueryPool queryPool_{};
    uint32_t timestampBits_{};
    float timestampPeriod_{};
    size_t timingCount_{};
    std::vector<double> timings_;
    void collectTiming(size_t frame);
};
