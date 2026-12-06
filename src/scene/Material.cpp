#include "scene/Material.hpp"
#include <png.h>
#include <zlib.h>
#include <stdexcept>
#include <algorithm>
#include <cstring>
#include <memory>
#include <cmath>

namespace {
constexpr size_t maxBytes = 128 * 1024 * 1024;
#ifdef PAINTER_TESTS
thread_local bool failPngAllocation = false;
#endif

uint32_t bigEndian(const uint8_t* p) {
    return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | uint32_t(p[3]);
}

// Validate metadata only. libpng checks CRCs and decodes the image.
void validatePngMetadata(std::span<const uint8_t> encoded) {
    size_t offset = 8;
    bool seenGamma = false, seenChroma = false, seenSrgb = false, end = false;
    while (offset < encoded.size()) {
        if (encoded.size() - offset < 12) throw std::runtime_error("Truncated PNG chunk");
        uint32_t length = bigEndian(encoded.data() + offset);
        if (length > encoded.size() - offset - 12) throw std::runtime_error("PNG chunk exceeds input");
        const uint8_t* type = encoded.data() + offset + 4;
        const uint8_t* data = type + 4;
        auto crc = crc32(0L, Z_NULL, 0);
        crc = crc32(crc, type, 4);
        crc = crc32(crc, data, length);
        if (crc != bigEndian(data + length)) throw std::runtime_error("PNG chunk CRC mismatch");
        auto is = [&](const char* name) { return std::memcmp(type, name, 4) == 0; };
        if (is("iCCP") || is("cICP") || is("mDCV") || is("cLLI")) throw std::runtime_error("Unsupported PNG colour profile");
        if (is("gAMA")) {
            if (seenGamma || length != 4 || std::abs(int64_t(bigEndian(data)) - 45455) > 5)
                throw std::runtime_error("Unsupported or invalid PNG gamma");
            seenGamma = true;
        }
        if (is("cHRM")) {
            constexpr uint32_t expected[]{31270,32900,64000,33000,30000,60000,15000,6000};
            if (seenChroma || length != 32) throw std::runtime_error("Invalid PNG chromaticities");
            for (size_t i = 0; i < 8; ++i)
                if (std::abs(int64_t(bigEndian(data + i*4)) - expected[i]) > 5)
                    throw std::runtime_error("Unsupported PNG chromaticities");
            seenChroma = true;
        }
        if (is("sRGB")) {
            if (seenSrgb || length != 1 || data[0] > 3) throw std::runtime_error("Invalid PNG sRGB metadata");
            seenSrgb = true;
        }
        offset += size_t(length) + 12;
        if (is("IEND")) { end = true; break; }
    }
    if (!end || offset != encoded.size()) throw std::runtime_error("Invalid PNG end chunk");
}
}

Materials::Materials() {
    addImage({1, 1, {255, 255, 255, 255}});
    addTexture({0, {}});
    addMaterial({});
}

uint32_t Materials::addImage(ImageData image) {
    if (!image.width || !image.height || image.width > 4096 || image.height > 4096
        || image.rgba.size() != size_t(image.width) * image.height * 4)
        throw std::invalid_argument("Invalid image dimensions or data");
    for (size_t i = 0; i < images_.size(); ++i) {
        auto& existing = images_[i];
        if (existing.width == image.width && existing.height == image.height && existing.rgba == image.rgba)
            return static_cast<uint32_t>(i);
    }
    size_t mipBytes = 0;
    uint32_t width = image.width, height = image.height;
    for (;;) {
        mipBytes += size_t(width) * height * 4;
        if (width == 1 && height == 1) break;
        width = std::max(1u, width / 2);
        height = std::max(1u, height / 2);
    }
    if (mipBytes > maxBytes - bytes_) throw std::runtime_error("Image and mip budget exceeded");
#ifdef PAINTER_TESTS
    if (failInsertion_) { failInsertion_ = false; throw std::bad_alloc(); }
#endif
    images_.push_back(std::move(image));
    bytes_ += mipBytes;
    return static_cast<uint32_t>(images_.size() - 1);
}

TextureId Materials::addTexture(TextureData texture) {
    (void)images_.at(texture.image);
    for (size_t i = 0; i < textures_.size(); ++i)
        if (textures_[i] == texture) return static_cast<TextureId>(i);
    textures_.push_back(texture);
    return static_cast<TextureId>(textures_.size() - 1);
}

MaterialId Materials::addMaterial(MaterialData material) {
    (void)textures_.at(material.texture);
    if ((material.alphaMode != AlphaMode::Opaque && material.alphaMode != AlphaMode::Mask) || !std::isfinite(material.alphaCutoff) || material.alphaCutoff < 0 || material.alphaCutoff > 1 || !std::isfinite(material.factor[3]) || material.factor[3] < 0 || material.factor[3] > 1 || (material.alphaMode == AlphaMode::Opaque && material.factor[3] != 1))
        throw std::invalid_argument("Invalid or unsupported material alpha");
    for (size_t i = 0; i < materials_.size(); ++i)
        if (materials_[i] == material) return static_cast<MaterialId>(i);
    materials_.push_back(material);
    return static_cast<MaterialId>(materials_.size() - 1);
}

#ifdef PAINTER_TESTS
void failNextPngAllocation() { failPngAllocation = true; }
#endif

ImageData decodePng(std::span<const uint8_t> encoded) {
    if (encoded.size() < 24 || encoded.size() > 64 * 1024 * 1024
        || png_sig_cmp(encoded.data(), 0, 8) != 0)
        throw std::runtime_error("Invalid PNG signature or encoded size");
    validatePngMetadata(encoded);
    png_image image{};
    struct ImageCleanup {
        png_image* image;
        ~ImageCleanup() { png_image_free(image); }
    } cleanup{&image};
    image.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&image, encoded.data(), encoded.size()))
        throw std::runtime_error("Invalid PNG header");
    if (!image.width || !image.height || image.width > 4096 || image.height > 4096
        || size_t(image.width) * image.height > maxBytes / 4) {
        throw std::runtime_error("PNG dimensions exceed budget");
    }
#ifdef PAINTER_TESTS
    if (failPngAllocation) { failPngAllocation = false; throw std::bad_alloc(); }
#endif
    image.format = PNG_FORMAT_RGBA;
    ImageData out{image.width, image.height, std::vector<uint8_t>(PNG_IMAGE_SIZE(image))};
    if (!png_image_finish_read(&image, nullptr, out.rgba.data(), 0, nullptr)) {
        throw std::runtime_error("PNG pixel decode failed");
    }
    return out;
}
