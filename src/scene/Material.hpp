#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include <array>

using TextureId = uint32_t;
using MaterialId = uint32_t;

struct ImageData {
    uint32_t width{}, height{};
    std::vector<uint8_t> rgba;
};

struct SamplerData {
    int magFilter = 9729;
    int minFilter = 9987;
    int wrapS = 10497;
    int wrapT = 10497;
    bool operator==(const SamplerData&) const = default;
};

struct TextureData {
    uint32_t image{};
    SamplerData sampler;
    bool operator==(const TextureData&) const = default;
};

enum class AlphaMode : uint32_t { Opaque, Mask };

struct MaterialData {
    TextureId texture{};
    std::array<float, 4> factor{1, 1, 1, 1};
    AlphaMode alphaMode{AlphaMode::Opaque};
    float alphaCutoff{0.5f};
    bool doubleSided{};
    bool operator==(const MaterialData&) const = default;
};

class Materials {
public:
    Materials();
    uint32_t addImage(ImageData image);
    TextureId addTexture(TextureData texture);
    MaterialId addMaterial(MaterialData material);
#ifdef PAINTER_TESTS
    void failNextImageInsertion() { failInsertion_ = true; }
    size_t diagnosticBytes() const { return bytes_; }
#endif
    const ImageData& image(uint32_t id) const { return images_.at(id); }
    const TextureData& texture(TextureId id) const { return textures_.at(id); }
    const MaterialData& material(MaterialId id) const { return materials_.at(id); }
    size_t materialCount() const { return materials_.size(); }
    size_t imageCount() const { return images_.size(); }
    size_t textureCount() const { return textures_.size(); }
private:
    std::vector<ImageData> images_;
    std::vector<TextureData> textures_;
    std::vector<MaterialData> materials_;
    size_t bytes_{};
#ifdef PAINTER_TESTS
    bool failInsertion_{};
#endif
};

ImageData decodePng(std::span<const uint8_t> encoded);
#ifdef PAINTER_TESTS
void failNextPngAllocation();
#endif
