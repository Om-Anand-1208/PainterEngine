#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "scene/Glb.hpp"
#include <SDL3/SDL_main.h>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){try{
 if(argc!=3)throw std::runtime_error("usage: foliage_gpu FILE OUTDIR");
 std::filesystem::create_directories(argv[2]);std::atomic_uint warnings{};
 {Window window(false);Device device;device.initialize(window,warnings);auto imported=loadGlb(argv[1]);std::vector<DrawItem> items;
  for(const auto& i:imported.items)items.push_back({i.mesh,i.object,i.material});
  for(int sun=0;sun<2;++sun){LightConfig light;light.direction=sun?glm::vec3(.6f,.8f,.45f):glm::vec3(-.5f,.85f,.45f);m8a::Config env;env.enabled=true;env.density=0;
   Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");renderer.initialize(imported.meshes,imported.materials,true,light,512,false,false,false,false,env);
   for(int distance=0;distance<2;++distance)for(int side=0;side<4;++side){
    float r=distance?7.f:3.5f;glm::vec3 positions[]={{0,1.65f,r},{r,1.65f,0},{0,1.65f,-r},{-r,1.65f,0}};
    Camera camera;camera.setView(positions[side],{0,1.05f,0});for(int i=0;i<3;++i)if(!renderer.draw(window.drawableSize(),false,camera,items))throw std::runtime_error("present failed");
    renderer.requestDiagnosticCapture();if(!renderer.draw(window.drawableSize(),false,camera,items))throw std::runtime_error("capture failed");auto data=renderer.readDiagnosticCapture();auto sz=window.drawableSize();
    if(data.size()!=sz.width*sz.height*4)throw std::runtime_error("unexpected extent");
    std::ofstream f(std::filesystem::path(argv[2])/("sun"+std::to_string(sun)+"-dist"+std::to_string(distance)+"-side"+std::to_string(side)+".bgra"),std::ios::binary);f.write((char*)data.data(),data.size());if(!f)throw std::runtime_error("write failed");
    std::cout<<"capture "<<sun<<' '<<distance<<' '<<side<<' '<<sz.width<<'x'<<sz.height<<'\n';
   }renderer.waitIdle();
  }
 }if(warnings)throw std::runtime_error("validation messages");return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
