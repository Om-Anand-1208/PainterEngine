#pragma once

#include "render/MeshBuffers.hpp"
#include "render/Textures.hpp"
#include <filesystem>
#include <memory>
#include "render/SkyPipeline.hpp"
#include "platform/mobile/HudPipeline.hpp"

struct SceneDraw {
    const MeshBuffers& meshes;
    std::span<const DrawItem> items;
    VkDescriptorSet camera;
    const Textures& textures;
    VkDescriptorSet shadow{};
    VkBuffer hudVertices{};
    uint32_t hudCount{};
    VkDescriptorSet panorama{};
};

class Pipeline {
public:
    explicit Pipeline(VkDevice device) : device_(device) {}
    ~Pipeline();
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    void initialize(VkFormat format, VkFormat depthFormat, VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout, const std::filesystem::path& shaderDir, VkImageLayout finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, bool diagnosticUnlit = false, bool explicitLod = false, bool diagnosticDepth = false, bool lighting = false, VkDescriptorSetLayout shadowLayout = VK_NULL_HANDLE, bool painterly = false, bool hybrid = false, bool environment = false, bool hud = false, bool softShadow = false, bool animeTone = false, bool paintedSky = false);
    void record(VkCommandBuffer cmd, VkFramebuffer framebuffer, VkExtent2D extent, const SceneDraw& draw) const;
    VkRenderPass renderPass() const { return pass_; }
#ifdef PAINTER_TESTS
    void setDiagnosticFailpoint(int point) { failpoint_ = point; }
#endif

private:
    VkDevice device_;
    VkRenderPass pass_{};
    VkPipelineLayout layout_{};
    VkPipeline pipeline_{};
    VkPipeline doublePipeline_{};
    std::unique_ptr<m8a::SkyPipeline> sky_;
    std::unique_ptr<painter::explore::HudPipeline> hud_;
#ifdef PAINTER_TESTS
    int failpoint_{};
#endif
    bool painterly_{};
    bool maskAllowed_{};
};
