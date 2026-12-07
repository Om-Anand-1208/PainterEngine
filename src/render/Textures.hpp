#pragma once
#include "render/Buffer.hpp"
#include "scene/Material.hpp"
#include <array>

class Textures {
public:
    explicit Textures(const Device& device) : device_(device) {}
    ~Textures();
    Textures(const Textures&) = delete;
    Textures& operator=(const Textures&) = delete;
    void initialize(const Materials& materials, VkCommandPool pool, bool coverageMips = false);
#ifdef PAINTER_TESTS
    void setDiagnosticFailpoint(int step) { failpoint_ = step; }
    std::array<size_t,3> diagnosticCounts() const { return {imageUploads_,descriptorAllocations_,descriptorUpdates_}; }
    VkImage diagnosticImage(uint32_t imageId) const { return images_.at(imageId).image; }
#endif
    const MaterialData& material(MaterialId id) const { return materials_.at(id); }
    uint32_t mipLevels(uint32_t imageId) const { return images_.at(imageId).levels; }
    VkDescriptorSetLayout layout() const { return layout_; }
    VkDescriptorSet set(MaterialId id) const { return textures_.at(materialTextures_.at(id)).set; }
private:
    struct Image {
        VkImage image{};
        VkDeviceMemory memory{};
        VkImageView view{};
        uint32_t levels{};
    };
    struct Texture {
        VkSampler sampler{};
        VkDescriptorSet set{};
    };
    const Device& device_;
    VkDescriptorSetLayout layout_{};
    VkDescriptorPool descriptorPool_{};
    std::vector<Image> images_;
    std::vector<Texture> textures_;
    std::vector<TextureId> materialTextures_;
    std::vector<MaterialData> materials_;
    std::vector<SamplerData> samplerKeys_;
    std::vector<VkSampler> samplers_;
    size_t imageUploads_{}, descriptorAllocations_{}, descriptorUpdates_{};
#ifdef PAINTER_TESTS
    int failpoint_{};
    void diagnosticStep() {
        if (failpoint_ > 0 && --failpoint_ == 0) throw std::runtime_error("Injected texture initialization failure");
    }
#else
    void diagnosticStep() {}
#endif
};
