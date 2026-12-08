#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "render/quality/transaction.hpp"
#include <SDL3/SDL_main.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <stdexcept>
static void checkit(bool x,const char* msg){if(!x)throw std::runtime_error(msg);}
int main(){try{std::atomic_uint warnings{};{
 Window window(false);Device device;device.initialize(window,warnings);MeshRegistry meshes;meshes.add(makeMesh(Shape::Cube),"cube");Materials mats;
 Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");
 renderer.initialize(meshes,mats,true,{},512,false,false,false,false,{}, {},false,80,false,true,true);
 Camera camera;camera.setView({0,0,8},{0,0,0});DrawItem cube{0,{glm::mat4(1),glm::vec4(.7f,.5f,.3f,1)},0};std::array<DrawItem,1> items{cube};
 auto draw=[&](){checkit(renderer.draw(window.drawableSize(),false,camera,items),"frame failed");};
 auto capture=[&](){renderer.requestDiagnosticCapture();draw();return renderer.readDiagnosticCapture();};
 draw();auto base=capture();auto gen=renderer.wsiGeneration();
 painter::quality::diagnosticFailpoint=2;bool rejected=false;
 try{renderer.applyRenderQuality(100,1024);}catch(const std::runtime_error& e){rejected=std::string(e.what()).find("Injected quality resource failure")!=std::string::npos;if(!rejected)throw;}
 painter::quality::diagnosticFailpoint=0;checkit(rejected,"failed to inject resource failure");
 checkit(renderer.wsiGeneration()==gen && renderer.requestedScale()==80,"rollback state changed");checkit(capture()==base,"rollback changed PCF/anime frame");
 renderer.applyRenderQuality(100,1024);draw();renderer.applyRenderQuality(80,512);draw();checkit(renderer.wsiGeneration()==gen,"quality recreated swapchain");checkit(capture()==base,"retry changed PCF/anime frame");renderer.waitIdle();
 std::cout<<"PASS enabled anime+PCF retained through injected failure, retry, preset roundtrip; WSI unchanged\n";
 }checkit(warnings.load()==0,"Vulkan validation messages");return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
