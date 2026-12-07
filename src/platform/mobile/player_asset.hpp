#pragma once
// Draft adapter for pinned MeshRegistry, Materials and ImportedScene APIs.
#include "scene/Glb.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include "explore.hpp"
namespace painter::explore {
inline DrawItem registerMannequin(const std::filesystem::path& path,MeshRegistry& meshes,Materials& materials){
    auto actor=loadGlb(path);
    if(actor.items.size()!=1)throw std::runtime_error("expected one mannequin item");
    const auto& item=actor.items.front();const auto& mesh=actor.meshes.at(item.mesh);
    auto material=actor.materials.material(item.material);auto texture=actor.materials.texture(material.texture);
    texture.image=materials.addImage(actor.materials.image(texture.image));material.texture=materials.addTexture(texture);
    auto mat=materials.addMaterial(material);auto meshId=meshes.add(mesh.data,"exploration-mannequin",mesh.hasUV);
    return DrawItem{meshId,item.object,mat};
}
inline DrawItem placeMannequin(DrawItem base,const Pose& p){
    base.object.model=glm::translate(glm::mat4(1),glm::vec3(p.feet.x,p.feet.y,p.feet.z))*glm::rotate(glm::mat4(1),-p.yaw,glm::vec3(0,1,0))*base.object.model;
    return base;
}
}
