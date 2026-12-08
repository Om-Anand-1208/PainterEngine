#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "render/quality/scaled_target.hpp"
#include <SDL3/SDL_main.h>
#include <iostream>

static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(){
 try{
  std::atomic_uint validation{};
  {
   Window window(false);Device device;device.initialize(window,validation);
   MeshRegistry meshes;meshes.add(makeMesh(Shape::Cube),"cube");Materials materials;
   Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");
   renderer.initialize(meshes,materials,true,{},512,false,false,false,false,{}, {},false,80);
   Camera camera;DrawItem item{0,{glm::mat4(1),glm::vec4(1)},0};
   auto draw=[&](bool resize){return renderer.draw(window.drawableSize(),resize,camera,std::span(&item,1));};
   require(draw(false),"initial frame failed");const auto previous=renderer.wsiGeneration();
   painter::quality::diagnosticFailpoint=1;bool rejected=false;
   try { (void)draw(true); }catch(const std::runtime_error& e){rejected=std::string(e.what()).find("Injected quality resource failure")!=std::string::npos;if(!rejected)throw;}
   painter::quality::diagnosticFailpoint=0;
   require(rejected,"resize allocation failure not reached");
   require(renderer.wsiGeneration()==0&&renderer.requestedScale()==80&&renderer.shadowSize()==512,"resize failure changed committed options");
   for(int i=0;i<120;++i)require(draw(false),"retry frame failed");
   require(renderer.wsiGeneration()>previous,"resize retry did not create new WSI");renderer.waitIdle();
   std::cout<<"PASS recreation failure then 120 frames at last committed quality; WSI "<<previous<<" -> "<<renderer.wsiGeneration()<<'\n';
  }
  require(validation.load()==0,"validation warning");return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
