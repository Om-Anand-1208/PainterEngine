#pragma once

#include "scene/Scene.hpp"
#include <string>

using MeshId = uint32_t;

struct RegisteredMesh {
    MeshData data;
    glm::vec3 minimum{};
    glm::vec3 maximum{};
    std::string name;
    bool hasUV{};
};

class MeshRegistry {
public:
    MeshId add(MeshData mesh, std::string name, bool hasUV = false);
    const RegisteredMesh& at(MeshId id) const { return meshes_.at(id); }
    size_t size() const { return meshes_.size(); }

private:
    std::vector<RegisteredMesh> meshes_;
};
