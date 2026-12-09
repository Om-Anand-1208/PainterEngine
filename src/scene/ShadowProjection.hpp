#pragma once
#include "scene/MeshRegistry.hpp"
#include "scene/DrawValidation.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <limits>

inline glm::mat4 shadowProjection(const MeshRegistry& meshes, std::span<const DrawItem> items, glm::vec3 direction) {
    validateDrawItems(items);
    if (items.empty()) throw std::invalid_argument("Shadow scene has no draw items");
    glm::dvec3 lo(std::numeric_limits<double>::max()), hi(-std::numeric_limits<double>::max());
    bool hasBounds=false;
    for (const auto& item:items) {
        if(item.skipShadow) continue;
        hasBounds=true;
        const auto& mesh=meshes.at(item.mesh);
        for(int i=0;i<8;++i) {
            glm::dvec3 p(i&1?mesh.maximum.x:mesh.minimum.x, i&2?mesh.maximum.y:mesh.minimum.y, i&4?mesh.maximum.z:mesh.minimum.z);
            p=glm::dvec3(glm::dmat4(item.object.model)*glm::dvec4(p,1));
            for(int c=0;c<3;++c) if (!std::isfinite(p[c]) || std::abs(p[c])>1e5) throw std::invalid_argument("Shadow bounds exceed local scene limits");
            lo=glm::min(lo,p); hi=glm::max(hi,p);
        }
    }
    if(!hasBounds) throw std::invalid_argument("Shadow scene has no bounded draw items");
    auto center=(lo+hi)*.5; double radius=glm::length(hi-lo)*.5;
    if (!std::isfinite(radius) || radius<1e-4 || radius>1e4) throw std::invalid_argument("Invalid local shadow scene bounds");
    double dlen=glm::length(glm::dvec3(direction));
    if (!std::isfinite(dlen) || dlen<1e-8) throw std::invalid_argument("Invalid shadow light direction");
    auto dir=glm::dvec3(direction)/dlen;
    auto up=std::abs(dir.y)>.95 ? glm::dvec3(1,0,0) : glm::dvec3(0,1,0);
    radius=radius*1.05+0.05;
    auto view=glm::lookAtRH(center+dir*(2*radius),center,up);
    auto proj=glm::orthoRH_ZO(-radius,radius,-radius,radius,.05,4*radius);
    proj[1][1]*=-1;
    glm::mat4 result(proj*view);
    for(int c=0;c<4;++c) for(int r=0;r<4;++r) if(!std::isfinite(result[c][r])) throw std::invalid_argument("Nonfinite shadow projection");
    return result;
}
