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

    void initialize(const MeshRegistry& registry, const Materials& materials, bool lighting = false, LightConfig light = {}, uint32_t shadowSize = 0, bool benchmark = false, bool painterly = false, bool hybrid = false, bool coverageMips = false, m8a::Config environment = {}, std::span<const DrawItem> shadowFitItems = {}, bool hud = false, unsigned scale = 100, bool forceComposite = false, bool softShadow = false, bool animeTone = false);
    bool draw(VkExtent2D pixels, bool resized, const Camera& camera, std::span<const DrawItem> items, std::span<const painter::explore::HudVertex> hud = {});
    int surfaceRotation() const { if (!swapchain_) return 0; auto t=swapchain_->transform(); return t==VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR ? 90 : t==VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR ? 180 : t==VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR ? 270 : 0; }
    void setEffects(m8b::Effects e) { effects_=m8b::validated(e); }
    void setLakeSplash(glm::vec4 splash) {
        for(int i=0;i<4;++i) if(!std::isfinite(splash[i])) throw std::invalid_argument("Invalid lake splash");
        if(splash.z<0 || splash.z>10 || (splash.w!=0 && splash.w!=1)) throw std::invalid_argument("Invalid lake splash");
        lakeSplash_=splash;
    }
    void setLakeDynamics(glm::vec4 wind, const std::array<glm::vec4,4>& ripples) {
        for(int i=0;i<4;++i) if(!std::isfinite(wind[i])) throw std::invalid_argument("Invalid lake wind");
        if(wind.z<0 || wind.z>1 || wind.w<0 || wind.w>m8b::tau || std::hypot(wind.x,wind.y)<.5f) throw std::invalid_argument("Invalid lake wind");
        for(const auto& ring:ripples) {
            for(int i=0;i<4;++i) if(!std::isfinite(ring[i]))throw std::invalid_argument("Invalid lake ripple");
            if(ring.z<0 || ring.z>3 || ring.w<0 || ring.w>1)throw std::invalid_argument("Invalid lake ripple");
        }
        lakeWind_=wind;lakeRipples_=ripples;
    }
    void applyRenderQuality(unsigned percent, uint32_t shadowSize);
    bool qualityChangeReady() const { return swapchain_ && !recreate_; }
    uint64_t wsiGeneration() const { return swapchain_ ? swapchain_->generation() : 0; }
    unsigned requestedScale() const { return scale_; }
    uint32_t shadowSize() const { return shadowSize_; }
    double lastQualityMs() const { return lastQualityMs_; }
    VkDeviceSize lastQualityImagePeakBytes() const { return lastQualityImagePeakBytes_; }
#ifdef PAINTER_TESTS
    void requestDiagnosticCapture() { captureRequested_=true; }
    std::vector<uint8_t> readDiagnosticCapture();
#endif
    void setScale(unsigned percent);
    void setFpsCap(unsigned cap);
    double lastGpuMs() const { return lastGpuMs_; }
    double displayHz() const { return swapchain_ ? swapchain_->displayHz() : -1; }
    void setShadowSize(uint32_t size);
    void resetTimingWindows();
    VkExtent2D sceneExtent() const { return swapchain_ ? swapchain_->sceneExtent() : VkExtent2D{}; }
    unsigned effectiveScale() const { return swapchain_ ? swapchain_->effectiveScale() : scale_; }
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
#ifdef PAINTER_TESTS
        std::unique_ptr<Buffer> capture;
        size_t captureBytes{};
#endif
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
    unsigned scale_{100};
    bool forceComposite_{};
    bool softShadow_{};
    bool animeTone_{};
    uint32_t shadowSize_{};
    double lastQualityMs_{};
    VkDeviceSize lastQualityImagePeakBytes_{};
    unsigned fpsCap_{};
    double lastGpuMs_{-1};
    LightConfig light_{};
    m8a::Config environment_{};
    m8b::Effects effects_{};
    glm::vec4 lakeSplash_{0,0,10,0};
    glm::vec4 lakeWind_{.8f,.6f,.45f,0.f};
    std::array<glm::vec4,4> lakeRipples_{};
    std::vector<DrawItem> shadowFitItems_;
    VkQueryPool queryPool_{};
    uint32_t timestampBits_{};
    float timestampPeriod_{};
    size_t timingCount_{};
    std::vector<double> timings_;
    std::array<std::vector<double>,3> passTimings_;
#ifdef __ANDROID__
    std::array<std::vector<double>,5> hostTimings_;
#endif
    void collectTiming(size_t frame);
#ifdef PAINTER_TESTS
    bool captureRequested_{};
    size_t capturedSlot_{static_cast<size_t>(-1)};
#endif
};
