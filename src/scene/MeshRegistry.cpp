#include "scene/MeshRegistry.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>

MeshId MeshRegistry::add(MeshData mesh, std::string name, bool hasUV) {
    try { validateMesh(mesh); }
    catch (const std::invalid_argument& e) {
        throw std::invalid_argument("Mesh '" + name + "': " + e.what());
    }
    if (meshes_.size() >= std::numeric_limits<MeshId>::max())
        throw std::overflow_error("Mesh registry is full");
    glm::vec3 minimum(std::numeric_limits<float>::max());
    glm::vec3 maximum(std::numeric_limits<float>::lowest());
    for (const auto& vertex : mesh.vertices) {
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(vertex.position[i]) || !std::isfinite(vertex.normal[i])
                || !std::isfinite(vertex.colour[i]))
                throw std::invalid_argument("Non-finite vertex component");
        }
        minimum = glm::min(minimum, vertex.position);
        maximum = glm::max(maximum, vertex.position);
    }
    auto id = static_cast<MeshId>(meshes_.size());
    meshes_.push_back({std::move(mesh), minimum, maximum, std::move(name), hasUV});
    return id;
}
