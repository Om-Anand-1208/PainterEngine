#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "render/quality/scaled_target.hpp"
#include "scene/Glb.hpp"
#include <SDL3/SDL_main.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <iostream>

static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
static size_t differences(const std::vector<uint8_t>& a,const std::vector<uint8_t>& b){
 require(a.size()==b.size(),"readback size mismatch");size_t count=0;for(size_t i=0;i<a.size();i+=4)if(!std::equal(a.begin()+i,a.begin()+i+3,b.begin()+i))++count;return count;
}
int main(){try{
 std::atomic_uint validation{};{
  Window window(false);Device device;device.initialize(window,validation);
  auto imported=loadGlb(PAINTER_M8B_POOL);auto& meshes=imported.meshes;auto& materials=imported.materials;
  MeshData panel;
  panel.vertices={{{-.7f,0,0},{0,0,1},{1,1,1},{0,0}},{{.7f,0,0},{0,0,1},{1,1,1},{1,0}},{{.7f,1.4f,0},{0,0,1},{1,1,1},{1,1}},{{-.7f,1.4f,0},{0,0,1},{1,1,1},{0,1}}};
  panel.indices={0,1,2,0,2,3};auto panelMesh=meshes.add(panel,"recovery-mask");
  auto image=materials.addImage({2,2,{255,255,255,255,255,255,255,0,255,255,255,0,255,255,255,255}});
  SamplerData sampler;sampler.magFilter=sampler.minFilter=9728;
  auto texture=materials.addTexture({image,sampler});
  auto mask=materials.addMaterial({texture,{.2f,.9f,.25f,1},AlphaMode::Mask,.5f,true});
  auto opaque=materials.addMaterial({texture,{.2f,.9f,.25f,1},AlphaMode::Opaque,.5f,true});
  std::vector<DrawItem> scene;for(const auto& item:imported.items){DrawItem d{item.mesh,item.object,item.material};if(meshes.at(item.mesh).name=="m8b_water_surface")d.water=true;scene.push_back(d);}
  DrawItem cutout{panelMesh,{glm::translate(glm::mat4(1),glm::vec3(0,.7f,0)),glm::vec4(1)},mask};scene.push_back(cutout);
  m8a::Config env;env.enabled=true;Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");
  renderer.initialize(meshes,materials,true,{},512,false,false,false,false,env,{},true,80);renderer.setEffects({0,1,1,0});
  Camera camera;camera.setView({.2f,2.7f,7.9f},{0,.85f,-3.2f});
  using V=painter::explore::HudVertex;const std::array<V,6> hud{{{-.9f,-.9f,1,1,1,1},{-.8f,-.9f,1,1,1,1},{-.8f,-.8f,1,1,1,1},{-.9f,-.9f,1,1,1,1},{-.8f,-.8f,1,1,1,1},{-.9f,-.8f,1,1,1,1}}};
  auto frames=[&](int n){for(int i=0;i<n;++i)require(renderer.draw(window.drawableSize(),false,camera,scene,hud),"presentation failed");};
  auto capture=[&](){renderer.requestDiagnosticCapture();frames(1);return renderer.readDiagnosticCapture();};
  auto reference=capture();const auto wsi=renderer.wsiGeneration();
  renderer.setEffects({0,0,1,0});auto noClouds=capture();renderer.setEffects({0,1,0,0});auto noWater=capture();renderer.setEffects({0,1,1,0});
  scene.back().material=opaque;auto noMask=capture();scene.back().material=mask;
  renderer.applyRenderQuality(80,0);auto noShadows=capture();renderer.applyRenderQuality(80,512);auto restored=capture();
  auto clouds=differences(reference,noClouds),water=differences(reference,noWater),cutoutPixels=differences(reference,noMask),shadows=differences(reference,noShadows);
  require(clouds&&water&&cutoutPixels&&shadows,"feature control produced no pixel difference");
  require(reference==restored,"successful shadow retry altered fixed scene");require(renderer.wsiGeneration()==wsi,"WSI changed");
  for(int point:{1,15,30}){
   painter::quality::diagnosticFailpoint=point;bool failed=false;
   try{renderer.applyRenderQuality(100,2048);}catch(const std::runtime_error& e){failed=std::string(e.what()).find("Injected quality")!=std::string::npos;if(!failed)throw;}
   painter::quality::diagnosticFailpoint=0;require(failed,"scene failpoint missed");require(renderer.wsiGeneration()==wsi&&renderer.requestedScale()==80&&renderer.shadowSize()==512,"scene rollback state changed");
   frames(point==1?120:2);require(capture()==reference,"fixed scene changed after failure");
  }
  renderer.applyRenderQuality(100,2048);frames(2);renderer.applyRenderQuality(80,512);require(capture()==reference,"scene changed after successful retry");
  renderer.waitIdle();std::cout<<"PASS production rollback scene: cloud pixels="<<clouds<<" water pixels="<<water<<" cutout pixels="<<cutoutPixels<<" shadow pixels="<<shadows<<"; readbacks identical; WSI="<<wsi<<'\n';
 }require(validation.load()==0,"Vulkan validation messages");return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
