#define LIGHT_DIAGNOSTIC
#define GROWTH_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include "scene/ShadowProjection.hpp"
#include <bit>
int main(int argc,char** argv){
 try{
  if(argc!=2)throw std::runtime_error("expected tree GLB");auto scene=loadGlb(argv[1]);
  MeshData floor;floor.vertices={{{-5,0,-5},{0,1,0},{1,1,1},{0,0}},{{-5,0,5},{0,1,0},{1,1,1},{0,1}},{{5,0,5},{0,1,0},{1,1,1},{1,1}},{{5,0,-5},{0,1,0},{1,1,1},{1,0}}};floor.indices={0,1,2,0,2,3};auto floorMesh=scene.meshes.add(floor,"receiver",true);DrawItem receiver{floorMesh,{glm::mat4(1),glm::vec4(1)},0};
  std::vector<DrawItem> items,leaves;for(const auto& i:scene.items){items.push_back({i.mesh,i.object,i.material});if(scene.materials.material(i.material).alphaMode==AlphaMode::Mask)leaves.push_back({i.mesh,i.object,i.material});}items.push_back(receiver);leaves.push_back(receiver);
  Camera camera;camera.setView({8.f,8.f,12.f},{0.f,1.f,0.f});auto vp=Camera::projection(float(extent.width)/extent.height)*camera.view();std::atomic_uint warnings{};
  {Window window(false);Device device;device.initialize(window,warnings);
   for(uint32_t size:{512u,1024u})for(bool coverage:{false,true})for(int phase=0;phase<2;++phase){
    LightConfig light;if(phase)light.direction={.55f,.7f,-.45f};auto lp=shadowProjection(scene.meshes,items,light.direction);
    Diagnostic depth(device);depth.init(false,false,&scene,vp,true,true,light,0,lp,false,false,nullptr,coverage);
    Diagnostic lit(device);lit.init(false,false,&scene,vp,false,true,light,0,lp,false,false,nullptr,coverage);
    Diagnostic shadow(device);shadow.init(false,false,&scene,vp,false,true,light,size,lp,false,false,nullptr,coverage);
    std::vector<DrawItem> floorOnly{receiver};
    for(int scenario=0;scenario<3;++scenario) {
     const auto& draw=scenario==0?items:(scenario==1?leaves:floorOnly);
     auto fullDepth=depth.draw(draw),floorDepth=depth.draw(std::span(&receiver,1));auto bright=lit.draw(draw),shade=shadow.draw(draw);size_t visible=0,dark=0;int maxDelta=0;
     for(size_t p=0;p<fullDepth.size();p+=4){float a,b;std::memcpy(&a,fullDepth.data()+p,4);std::memcpy(&b,floorDepth.data()+p,4);if(b<.2f||b>=1.f||std::bit_cast<uint32_t>(a)!=std::bit_cast<uint32_t>(b))continue;++visible;int delta=int(bright[p])+int(bright[p+1])+int(bright[p+2])-int(shade[p])-int(shade[p+1])-int(shade[p+2]);if(delta>=12)++dark;maxDelta=std::max(maxDelta,delta);}
     std::cout<<"receiver shadow="<<size<<" policy="<<(coverage?"coverage":"ordinary")<<" light="<<phase<<" casters="<<(scenario==0?"full-tree":(scenario==1?"foliage":"receiver-only"))<<" visible="<<visible<<" darkened="<<dark<<" maxRGBsumDelta="<<maxDelta<<"\n";
     if(visible<100||(scenario<2 && dark==0))throw std::runtime_error("receiver shadow not measured");
    }
   }
  }
  if(warnings)throw std::runtime_error("Vulkan validation warning");
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
