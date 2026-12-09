#include "scene/Lighting.hpp"
#include "scene/WaterValidation.hpp"
#include "scene/Glb.hpp"
#include <iostream>
#include <stdexcept>
void require(bool x,const char* msg){if(!x)throw std::runtime_error(msg);}
int main(int argc,char** argv){
 if(argc!=2) return 2;
 auto scene=loadGlb(argv[1]); unsigned count=0;
 for(const auto& imported:scene.items) {
  auto& mesh=scene.meshes.at(imported.mesh); if(mesh.name!="m8b_water_surface")continue;
  DrawItem item{imported.mesh,imported.object,imported.material}; auto material=scene.materials.material(item.material);
  validateWaterSurface(mesh,item,material); ++count;
  auto mustReject=[&](const RegisteredMesh& m,const DrawItem& d,const MaterialData& mat){bool rejected=false;try{validateWaterSurface(m,d,mat);}catch(const std::invalid_argument&){rejected=true;}require(rejected,"water validation accepted invalid surface");};
  auto badMaterial=material;badMaterial.alphaMode=AlphaMode::Mask;mustReject(mesh,item,badMaterial);
  badMaterial=material;badMaterial.doubleSided=true;mustReject(mesh,item,badMaterial);
  auto bad=item;bad.object.model[0][0]=-1;mustReject(mesh,bad,material);
  bad=item;bad.object.model[1][1]=0;mustReject(mesh,bad,material);
  auto badMesh=mesh;badMesh.data.vertices[0].normal.y=-1;mustReject(badMesh,item,material);
  badMesh=mesh;badMesh.data.vertices[0].position.y+=.2f;mustReject(badMesh,item,material);
 }
 require(count==1,"expected exactly one water surface");
 require(sizeof(FrameUniform)==336 && offsetof(FrameUniform,effects)==304 && offsetof(FrameUniform,lakeSplash)==320,"std140 effects tail");
 require(std::abs(m8b::ripple(.2f,.3f,0)-m8b::ripple(.2f,.3f,m8b::tau))<.00002f,"phase periodicity");
 bool rejected=false;try{m8b::validated({0,0,2,0});}catch(const std::invalid_argument&){rejected=true;}require(rejected,"invalid effect value");
 std::cout<<"PASS water surface validation, std140 tail and phase bounds\n";
}
