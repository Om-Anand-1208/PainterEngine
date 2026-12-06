#include "scene/MeshPacking.hpp"
#include "scene/CheckedLimits.hpp"
#include <climits>
#include <stdexcept>

PackedMeshes packMeshes(const MeshRegistry& registry) {
    PackedMeshes packed;
    packed.ranges.reserve(registry.size());
    for (size_t i = 0; i < registry.size(); ++i) {
        const auto& mesh = registry.at(static_cast<MeshId>(i)).data;
        checkedTotal(packed.vertices.size(), mesh.vertices.size(), INT32_MAX, "Vertex draw range exceeded");
        checkedTotal(packed.indices.size(), mesh.indices.size(), UINT32_MAX, "Index draw range exceeded");
        validateMesh(mesh);
        packed.ranges.push_back({static_cast<uint32_t>(packed.indices.size()),
            static_cast<uint32_t>(mesh.indices.size()), static_cast<int32_t>(packed.vertices.size())});
        packed.vertices.insert(packed.vertices.end(), mesh.vertices.begin(), mesh.vertices.end());
        packed.indices.insert(packed.indices.end(), mesh.indices.begin(), mesh.indices.end());
    }
    if (packed.vertices.empty() || packed.indices.empty()) throw std::runtime_error("No geometry to upload");
    return packed;
}
