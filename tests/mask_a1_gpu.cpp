#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cstring>
int main(int argc,char** argv) {
 try {
  if(argc!=3) throw std::runtime_error("fixtures required");
  std::atomic_uint warnings{};
  {
   auto fixture=loadGlb(argv[1]); auto defaults=loadGlb(argv[2]);
   const auto& defaultMaterial=defaults.materials.material(defaults.items.at(0).material);
   if(defaultMaterial.alphaMode!=AlphaMode::Mask || defaultMaterial.alphaCutoff!=.5f) throw std::runtime_error("Default MASK cutoff mismatch");
   std::cout << "imported default cutoff " << defaultMaterial.alphaCutoff << '\n';
   Window window(false); Device device; device.initialize(window,warnings);
   LightConfig light{{0,0,1},{1,1,1},{0,0,0}};
   Diagnostic colour(device); colour.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),false,false,&fixture);
   Diagnostic depth(device); depth.init(false,false,nullptr,glm::mat4(1),true,true,light,0,glm::mat4(1),false,false,&fixture);
   DrawItem back{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1,0,0,1)},0};
   DrawItem front{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f)),glm::vec4(1)},colour.maskMaterial};
   std::array<DrawItem,2> draw{back,front};
   auto c=colour.draw(draw);auto d=depth.draw(draw);std::ranges::reverse(draw);if(colour.draw(draw)!=c || depth.draw(draw)!=d) throw std::runtime_error("Distinct-depth order changed");
   for(int i=0;i<4;++i) {
    int x=2+4*i,y=2; auto at=(y*16+x)*4;float z;std::memcpy(&z,d.data()+at,4);
    std::cout << "alpha-column " << i << " RGB " << int(c[at]) << "," << int(c[at+1]) << "," << int(c[at+2]) << " depth " << z << '\n';
    if(i<2) { if(c[at]<240 || c[at+1]>10 || std::abs(z-.7f)>.001f) throw std::runtime_error("Hole color/depth mismatch"); }
    else { if(c[at]<240 || c[at+1]<240 || std::abs(z-.3f)>.001f) throw std::runtime_error("Kept color/depth mismatch"); }
   }
   front.material=colour.maskHalf;draw={back,front};c=colour.draw(draw);d=depth.draw(draw);float z;std::memcpy(&z,d.data()+(2*16+14)*4,4);if(std::abs(z-.3f)>.001f)throw std::runtime_error("Equality cutoff failed");
   std::cout << "factor .5 and alpha 255 equality depth " << z << '\n';
   std::memcpy(&z,d.data()+(2*16+10)*4,4);if(std::abs(z-.7f)>.001f)throw std::runtime_error("Factor multiplication failed");
   front.material=colour.maskMaterial;front.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,.8f))*glm::rotate(glm::mat4(1),glm::radians(180.f),glm::vec3(0,1,0));draw={back,front};c=colour.draw(draw);if(c[(2*16+2)*4+1]>10)throw std::runtime_error("Back face not culled");
   std::cout << "single-sided back face culled; factor-reduced 128 discarded\n";
   front.material=colour.maskWhite;front.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f));draw={back,front};c=colour.draw(draw);d=depth.draw(draw);std::memcpy(&z,d.data()+(2*16+2)*4,4);if(c[(2*16+2)*4+1]<240 || std::abs(z-.3f)>.001f)throw std::runtime_error("White fallback MASK failed");
   std::cout << "untextured white fallback depth " << z << '\n';
  }
  if(warnings)throw std::runtime_error("Vulkan validation warning"); return 0;
 } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
