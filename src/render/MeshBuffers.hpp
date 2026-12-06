#pragma once
#include "render/Buffer.hpp"
#include "scene/MeshPacking.hpp"
#include <array>

class MeshBuffers {
public:
    void upload(const Device& device, VkCommandPool pool, const MeshRegistry& registry);
    void bind(VkCommandBuffer cmd) const;
    void draw(VkCommandBuffer cmd, MeshId mesh) const;

private:
    std::vector<MeshRange> ranges_;
    Buffer vertices_, indices_;
};
