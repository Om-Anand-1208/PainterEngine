#pragma once
#include "scene/MeshRegistry.hpp"

struct MeshRange {
    uint32_t firstIndex, count;
    int32_t baseVertex;
};

struct PackedMeshes {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<MeshRange> ranges;
};

PackedMeshes packMeshes(const MeshRegistry& registry);
