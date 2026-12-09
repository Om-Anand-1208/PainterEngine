#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "render/quality/transaction.hpp"
#include <SDL3/SDL_main.h>
#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <cmath>
#include <iostream>
static void require(bool v,const char* m){if(!v)throw std::runtime_error(m);}
int main(){try{std::atomic_uint warnings{};{
 Window window(false);Device device;device.initialize(window,warnings);
 MeshRegistry meshes;meshes.add(makeMesh(Shape::Cube),"unused");Materials materials;
 ImageData image;image.width=256;image.height=128;image.rgba.resize(image.width*image.height*4);
 for(unsigned y=0;y<image.height;++y)for(unsigned x=0;x<image.width;++x){auto v=x<32||x>=224?40:x<96?90:x<160?150:220;auto i=4*(y*image.width+x);image.rgba[i]=image.rgba[i+1]=image.rgba[i+2]=v;image.rgba[i+3]=255;}
 auto imageId=materials.addImage(std::move(image));SamplerData sampler;sampler.wrapT=33071;auto texture=materials.addTexture({imageId,sampler});MaterialData mat;mat.texture=texture;
 m8a::Config env;env.enabled=true;env.panoramaMaterial=materials.addMaterial(mat);
 Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");renderer.initialize(meshes,materials,true,{},0,false,false,false,false,env,{},false,100);
 Camera camera;std::vector<DrawItem> scene;
 auto capture=[&](glm::vec3 eye,glm::vec3 dir){camera.setView(eye,eye+dir);renderer.requestDiagnosticCapture();require(renderer.draw(window.drawableSize(),false,camera,scene),"draw failed");return renderer.readDiagnosticCapture();};
 auto center=[&](const std::vector<uint8_t>& p){auto e=window.drawableSize();auto i=4*(size_t(e.height/2)*e.width+e.width/2);return int(p.at(i));};
 const std::array<glm::vec3,4> dirs{{{1,.3f,0},{0,.3f,-1},{-1,.3f,0},{0,.3f,1}}};const std::array<int,4> expected{{150,90,40,220}};
 for(size_t i=0;i<dirs.size();++i){auto a=capture({0,0,0},dirs[i]);auto c=center(a);std::cout<<"direction "<<i<<" center="<<c<<" expected="<<expected[i]<<'\n';require(std::abs(c-expected[i])<=3,"panorama direction sample mismatch");auto b=capture({7,2,-4},dirs[i]);require(std::abs(center(b)-c)<=1,"sky changed under translation");}
 auto seamA=capture({0,0,0},{-1,.3f,.001f});auto seamB=capture({0,0,0},{-1,.3f,-.001f});
 require(std::abs(center(seamA)-center(seamB))<=1 && std::abs(center(seamA)-40)<=3,"panorama seam mismatch");
 camera.setVerticalFov(20.f);auto zoomed=capture({0,0,0},dirs[0]);require(std::abs(center(zoomed)-150)<=3,"zoom changed center direction");camera.setVerticalFov(52.f);
 auto reference=capture({0,0,0},dirs[0]);auto generation=renderer.wsiGeneration();
 painter::quality::diagnosticFailpoint=2;bool failed=false;try{renderer.applyRenderQuality(80,0);}catch(const std::runtime_error& e){failed=std::string(e.what()).find("Injected quality")!=std::string::npos;if(!failed)throw;}painter::quality::diagnosticFailpoint=0;
 require(failed,"failed to inject resource allocation failure");require(renderer.wsiGeneration()==generation,"swapchain changed after failure");require(capture({0,0,0},dirs[0])==reference,"sky changed after failed quality change");
 renderer.applyRenderQuality(80,0);capture({0,0,0},dirs[0]);renderer.applyRenderQuality(100,0);require(capture({0,0,0},dirs[0])==reference,"sky changed after quality retry");renderer.waitIdle();
 std::cout<<"PASS panorama cardinal directions, seam, translation, zoom center, failed resource rollback and retry\n";
 }require(warnings.load()==0,"Vulkan validation messages");return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
