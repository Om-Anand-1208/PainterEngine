#pragma once
#include "scene/MeshRegistry.hpp"
#include "scene/Material.hpp"
#include <glm/gtc/matrix_inverse.hpp>
#include <cmath>
#include <stdexcept>

// Only the explicitly designated horizontal opaque surface enters the water path.
inline void validateWaterSurface(const RegisteredMesh& mesh,const DrawItem& item,const MaterialData& material) {
    if (material.alphaMode!=AlphaMode::Opaque || material.doubleSided)
        throw std::invalid_argument("Water requires opaque single-sided material");
    for(int c=0;c<4;++c) for(int r=0;r<4;++r)
        if(!std::isfinite(item.object.model[c][r])) throw std::invalid_argument("Nonfinite water transform");
    const glm::mat3 linear(item.object.model);
    const float determinant=glm::determinant(linear);
    if(!std::isfinite(determinant) || determinant<=1e-8f) throw std::invalid_argument("Water transform must be nonsingular and orientation preserving");
    if(mesh.data.vertices.empty()) throw std::invalid_argument("Water surface has no vertices");
    auto first=glm::vec3(item.object.model*glm::vec4(mesh.data.vertices.front().position,1));
    if(!std::isfinite(first.y)) throw std::invalid_argument("Invalid water height");
    auto normalMatrix=glm::inverseTranspose(linear);
    for (const auto& v:mesh.data.vertices) {
        auto p=glm::vec3(item.object.model*glm::vec4(v.position,1));
        auto n=normalMatrix*v.normal;const float len=glm::length(n);
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||std::abs(p.y-first.y)>1e-4f ||
           !std::isfinite(len)||len<1e-8f || n.y/len<.999f)
            throw std::invalid_argument("Water must be horizontal, coplanar and upward facing");
    }
}
