#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "scene/Glb.hpp"
#include <SDL3/SDL_main.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv) { try {
 if (argc!=3 && argc!=4) throw std::runtime_error("usage: m8c_hero_gpu asset.glb out-dir [bright]");
 const bool bright=argc==4 && std::string(argv[3])=="bright";
 if(argc==4 && !bright)throw std::runtime_error("unknown palette");
 std::filesystem::create_directories(argv[2]);
 std::atomic_uint validation{};
 {
  Window window(false); Device device; device.initialize(window,validation);
  auto imported=loadGlb(argv[1]); std::vector<DrawItem> scene;
  for(const auto& i:imported.items)scene.push_back({i.mesh,i.object,i.material});
  if(scene.empty())throw std::runtime_error("empty asset");
  for(int sun=0;sun<2;++sun){
   LightConfig light; light.direction=sun?glm::vec3(.6f,.8f,.45f):glm::vec3(-.5f,.85f,.45f);
   if(bright){light.ambient={.30f,.35f,.40f};light.direct={.68f,.60f,.48f};}
   m8a::Config environment;environment.enabled=true;environment.density=0;
   Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");
   renderer.initialize(imported.meshes,imported.materials,true,light,1024,false,false,false,false,environment);
   Camera camera;
   for(int view=0;view<3;++view){
    if(view==0)camera.setView({0,1.65f,7.5f},{0,2.1f,0});
    if(view==1)camera.setView({3.6f,1.65f,5.8f},{0,2.0f,0});
    if(view==2)camera.setView({0,1.65f,7.5f},{0,2.1f,0});
    if(bright && view!=1)camera.setView({0,1.65f,4.8f},{0,1.5f,0});
    if(bright && view==1)camera.setView({2.8f,1.65f,4.8f},{0,1.5f,0});
    camera.setVerticalFov(view==2?28.f:52.f);
    for(int i=0;i<4;++i)if(!renderer.draw(window.drawableSize(),false,camera,scene))throw std::runtime_error("present failed");
    renderer.requestDiagnosticCapture();
    if(!renderer.draw(window.drawableSize(),false,camera,scene))throw std::runtime_error("capture present failed");
    auto bytes=renderer.readDiagnosticCapture(); auto size=window.drawableSize();
    if(bytes.size()!=size.width*size.height*4)throw std::runtime_error("unexpected pixel count");
    std::ofstream out(std::filesystem::path(argv[2])/("sun"+std::to_string(sun)+"-view"+std::to_string(view)+".bgra"),std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());if(!out)throw std::runtime_error("output failed");
    std::cout<<"capture sun="<<sun<<" view="<<view<<" width="<<size.width<<" height="<<size.height<<" bytes="<<bytes.size()<<'\n';
   }
   renderer.waitIdle();
  }
 }
 if(validation.load())throw std::runtime_error("Vulkan validation messages");
 return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;} }
