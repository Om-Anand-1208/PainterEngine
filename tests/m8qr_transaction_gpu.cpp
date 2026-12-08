#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "render/quality/scaled_target.hpp"
#include <SDL3/SDL_main.h>
#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string_view>

static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
struct Config { unsigned scale;uint32_t shadow;const char* name; };
int main(int argc,char** argv){
 try {
  const int frames=argc>1?std::atoi(argv[1]):2;
  const int firstTransition=argc>2?std::atoi(argv[2]):0;
  const int firstPoint=argc>3?std::atoi(argv[3]):1;
  const int lastTransition=argc>4?std::atoi(argv[4]):2;
  const int lastPoint=argc>5?std::atoi(argv[5]):150;
  require(frames>0&&frames<=120,"invalid frame count");
  require(firstTransition>=0&&firstTransition<3&&firstPoint>0&&firstPoint<=150,"invalid resume point");
  require(lastTransition>=firstTransition&&lastTransition<3&&lastPoint>=firstPoint&&lastPoint<=150,"invalid end point");
  std::atomic_uint validation{};
  {
   Window window(false);
   if(argc>6 && std::string_view(argv[6])=="small") {
    int count=0;SDL_Window** windows=SDL_GetWindows(&count);require(windows&&count==1,"test window unavailable");
    auto* native=windows[0];SDL_free(windows);
    require(SDL_SetWindowSize(native,320,180)&&SDL_SyncWindow(native),"test window resize failed");
   }
   Device device;device.initialize(window,validation);
   MeshRegistry meshes;meshes.add(makeMesh(Shape::Cube),"cube");Materials materials;
   m8a::Config environment;environment.enabled=true;
   DrawItem front{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.7f)),glm::vec4(1,.15f,.15f,1)},0};
   DrawItem back{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,-1.2f)),glm::vec4(.15f,.15f,1,1)},0};
   const std::array<DrawItem,2> shadowFit{front,back};
   Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");
   renderer.initialize(meshes,materials,true,{},512,false,false,false,false,environment,shadowFit,true,80);
   Camera camera;camera.setView({0,0,8},{0,0,0});std::vector<DrawItem> scene{front};
   using V=painter::explore::HudVertex;
   const std::array<V,6> hud{{{-.9f,-.9f,1,1,1,1},{-.8f,-.9f,1,1,1,1},{-.8f,-.8f,1,1,1,1},{-.9f,-.9f,1,1,1,1},{-.8f,-.8f,1,1,1,1},{-.9f,-.8f,1,1,1,1}}};
   auto present=[&](int count){for(int i=0;i<count;++i){bool success=false;for(int n=0;n<30&&!success;++n)success=renderer.draw(window.drawableSize(),false,camera,scene,hud);require(success,"failed to present frame");}};
   auto capture=[&](){renderer.requestDiagnosticCapture();present(1);return renderer.readDiagnosticCapture();};
   present(2);const auto wsi=renderer.wsiGeneration();require(wsi!=0,"missing WSI generation");
   auto frontImage=capture();scene={back};auto backImage=capture();scene={front,back};auto depthImage=capture();
   const auto size=window.drawableSize();const size_t center=(size_t(size.height/2)*size.width+size.width/2)*4;
   require(center+3<frontImage.size(),"invalid readback extent");
   require(!std::equal(frontImage.begin()+center,frontImage.begin()+center+3,backImage.begin()+center),"depth controls indistinguishable");
   require(std::equal(frontImage.begin()+center,frontImage.begin()+center+3,depthImage.begin()+center),"near object did not win depth test");
   scene={back,front};require(capture()==depthImage,"draw order changed depth result");scene={front,back};
   const size_t marker=(size_t(size.height*0.075f)*size.width+size_t(size.width*0.075f))*4;
   require(marker+2<depthImage.size()&&depthImage[marker]>=250&&depthImage[marker+1]>=250&&depthImage[marker+2]>=250,"native HUD marker missing");
   std::cout<<"PASS production depth winner, order and native HUD pixel\n";
   const std::array<Config,3> states{{{80,512,"medium"},{100,2048,"ultra"},{65,512,"low"}}};
   unsigned total=0;
   for(size_t transition=static_cast<size_t>(firstTransition);transition<=static_cast<size_t>(lastTransition);++transition){
    const auto old=states[transition],next=states[(transition+1)%states.size()];
    renderer.applyRenderQuality(old.scale,old.shadow);present(2);auto reference=capture();
    int reached=0;
    for(int point=transition==static_cast<size_t>(firstTransition)?firstPoint:1;point<=lastPoint;++point){
     painter::quality::diagnosticFailpoint=point;bool rejected=false;
     try{renderer.applyRenderQuality(next.scale,next.shadow);}catch(const std::runtime_error& e){rejected=std::string(e.what()).find("Injected quality resource failure")!=std::string::npos;if(!rejected)throw;}
     painter::quality::diagnosticFailpoint=0;
     if(!rejected){
      require(renderer.requestedScale()==next.scale&&renderer.shadowSize()==next.shadow,"successful commit wrong");
      require(renderer.wsiGeneration()==wsi,"WSI changed on success");present(2);break;
     }
     ++reached;++total;
     require(renderer.requestedScale()==old.scale&&renderer.shadowSize()==old.shadow,"rejection changed configuration");
     require(renderer.wsiGeneration()==wsi,"WSI changed on rejection");present(frames);
     require(capture()==reference,"GPU readback changed after rejected transaction");
     renderer.applyRenderQuality(next.scale,next.shadow);require(renderer.wsiGeneration()==wsi,"WSI changed on retry");present(2);
     renderer.applyRenderQuality(old.scale,old.shadow);present(2);
     require(validation.load()==0,"validation warning during transaction");
     std::cout<<old.name<<"->"<<next.name<<" failpoint="<<point<<" retained_frames="<<frames<<" readback=identical retry=pass wsi="<<wsi<<std::endl;
     if(point==150)throw std::runtime_error("failure-point bound exhausted");
    }
    require(reached>0,"no candidate failures reached");
    std::cout<<old.name<<"->"<<next.name<<" failure_stages="<<reached<<'\n';
   }
   renderer.waitIdle();std::cout<<"PASS production failures="<<total<<" retained_frames_each="<<frames<<" WSI="<<wsi<<'\n';
  }
  require(validation.load()==0,"Vulkan validation errors");return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
