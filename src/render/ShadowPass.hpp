#pragma once
#include "render/ShadowMaps.hpp"
#include "render/MeshBuffers.hpp"
#include "render/Textures.hpp"
#include <filesystem>

class ShadowPass {
public:
    explicit ShadowPass(const Device& device):device_(device),maps_(device) {}
    ~ShadowPass();
    void initialize(uint32_t size, const std::filesystem::path& shaders);
    void record(VkCommandBuffer cmd,size_t frame,const glm::mat4& projection,const MeshBuffers& meshes,std::span<const DrawItem> items,const Textures& textures) const;
    VkDescriptorSetLayout descriptorLayout() const { return descriptorLayout_; }
    VkDescriptorSet descriptor(size_t frame) const { return sets_.at(frame); }
    VkDeviceSize allocationBytes() const { return maps_.allocationBytes(); }
#ifdef PAINTER_TESTS
    VkImage diagnosticImage(size_t frame) const { return maps_.image(frame); }
    VkFormat diagnosticFormat() const { return maps_.format(); }
    bool diagnosticReadbackSupported() const { return maps_.supportsReadback(); }
#endif
private:
    const Device& device_;
    ShadowMaps maps_;
    uint32_t size_{};
    VkRenderPass pass_{};
    std::array<VkFramebuffer,2> framebuffers_{};
    VkDescriptorSetLayout descriptorLayout_{};
    VkDescriptorPool pool_{};
    std::array<VkDescriptorSet,2> sets_{};
    VkPipelineLayout layout_{};
    VkPipeline pipeline_{};
    VkPipelineLayout maskLayout_{};
    VkPipeline maskPipeline_{};
    VkPipeline doublePipeline_{};
    VkPipeline maskDoublePipeline_{};
};
