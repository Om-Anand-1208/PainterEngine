#include "scene/Glb.hpp"
#include <glm/common.hpp>
#include <iostream>
#include <stdexcept>
int main(int argc,char**argv){try{
 if(argc!=3)throw std::runtime_error("expected original and reference GLBs");auto a=loadGlb(argv[1]),b=loadGlb(argv[2]);
 if(a.meshes.size()!=b.meshes.size() || a.items.size()!=b.items.size() || a.materials.imageCount()!=b.materials.imageCount() || a.materials.materialCount()!=b.materials.materialCount() || a.materials.textureCount()!=b.materials.textureCount())throw std::runtime_error("imported registry size differs");
 for(size_t i=0;i<a.materials.imageCount();++i){auto&x=a.materials.image(i);auto&y=b.materials.image(i);if(x.width!=y.width||x.height!=y.height||x.rgba!=y.rgba)throw std::runtime_error("decoded base images differ");}
 for(size_t i=0;i<a.materials.textureCount();++i){auto&x=a.materials.texture(i);auto&y=b.materials.texture(i);if(x.image!=y.image||x.sampler.wrapS!=y.sampler.wrapS||x.sampler.wrapT!=y.sampler.wrapT)throw std::runtime_error("reference sampler or image differs");if(i==0){if(!(x.sampler==y.sampler))throw std::runtime_error("default white sampler changed");}else if(y.sampler.minFilter!=9729||y.sampler.magFilter!=9729)throw std::runtime_error("reference sampler is not base linear");}
 for(size_t i=0;i<a.materials.materialCount();++i)if(!(a.materials.material(i)==b.materials.material(i)))throw std::runtime_error("material semantics differ");
 for(size_t i=0;i<a.meshes.size();++i){auto&x=a.meshes.at(i).data;auto&y=b.meshes.at(i).data;if(x.indices!=y.indices||x.vertices.size()!=y.vertices.size())throw std::runtime_error("mesh topology differs");for(size_t j=0;j<x.vertices.size();++j){auto&u=x.vertices[j];auto&v=y.vertices[j];if(!glm::all(glm::equal(u.position,v.position))||!glm::all(glm::equal(u.normal,v.normal))||!glm::all(glm::equal(u.colour,v.colour))||!glm::all(glm::equal(u.uv,v.uv)))throw std::runtime_error("mesh vertices differ");}}
 for(size_t i=0;i<a.items.size();++i){auto&x=a.items[i];auto&y=b.items[i];if(x.mesh!=y.mesh||x.material!=y.material||!glm::all(glm::equal(x.object.tint,y.object.tint)))throw std::runtime_error("draw assignments or tint differ");for(int col=0;col<4;++col)if(!glm::all(glm::equal(x.object.model[col],y.object.model[col])))throw std::runtime_error("draw transform differs");}
 std::cout<<"PASS identical decoded images, meshes, materials, draw transforms and wrap; GLB reference min/mag 9729\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
