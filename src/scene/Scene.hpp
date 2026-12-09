#pragma once

#include <glm/glm.hpp>
#include "scene/Art.hpp"
#include <cstdint>
#include <cstddef>
#include <vector>

struct Vertex {
    glm::vec3 position, normal, colour;
    glm::vec2 uv{};
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

enum class Shape { Plane, Cube, Sphere, Count };
MeshData makeMesh(Shape shape);
void validateMesh(const MeshData& mesh);

struct ObjectData {
    glm::mat4 model;
    glm::vec4 tint;
};
static_assert(sizeof(ObjectData) == 80 && offsetof(ObjectData, tint) == 64);
static_assert(sizeof(ObjectData) + sizeof(ArtProfile) + sizeof(glm::vec4) <= 128);

struct DrawItem {
    uint32_t mesh;
    ObjectData object;
    uint32_t material{};
    ArtProfile art{};
    bool water{}; // Explicit opt-in scene tag, not inferred from colour.
    bool lakeWater{}; // Separate visual treatment for the jungle lake.
    bool skipShadow{}; // Small dynamic effects need not cast or alter shadow bounds.
    bool paintedWater{}; // Opt-in R4 material override, never inferred from colour.
};
std::vector<DrawItem> makeScene();
