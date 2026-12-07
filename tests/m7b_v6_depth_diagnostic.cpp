#define ARCH_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include <bit>
#include <iomanip>
#include <limits>

int main(int argc,char** argv) {
 try {
  if(argc!=2) throw std::runtime_error("Expected courtyard GLB");
  std::atomic_uint warnings{};
  {
   auto scene=loadGlb(argv[1]);glm::vec3 lo(std::numeric_limits<float>::max()),hi(std::numeric_limits<float>::lowest());
   std::vector<DrawItem> items;
   for(const auto& i:scene.items) {
    items.push_back({i.mesh,i.object,i.material});const auto& mesh=scene.meshes.at(i.mesh);
    for(int c=0;c<8;++c) {glm::vec3 v(c&1?mesh.maximum.x:mesh.minimum.x,c&2?mesh.maximum.y:mesh.minimum.y,c&4?mesh.maximum.z:mesh.minimum.z);v=glm::vec3(i.object.model*glm::vec4(v,1));lo=glm::min(lo,v);hi=glm::max(hi,v);}
   }
   Camera camera;camera.fit(lo,hi);auto vp=Camera::projection(float(extent.width)/extent.height)*camera.view();
   Window window(false);Device device;device.initialize(window,warnings);LightConfig light{};
   Diagnostic depth(device);depth.init(false,false,&scene,vp,true,true,light,0,glm::mat4(1),true,false,nullptr,true);
   Diagnostic colour(device);colour.init(false,false,&scene,vp,false,true,light,0,glm::mat4(1),true,false,nullptr,true);
   const std::array<std::pair<int,int>,5> points{{{436,248},{554,283},{576,328},{573,337},{639,353}}};
   for(size_t i=0;i<items.size();++i)items[i].art=makeArtPreset(ArtPreset::Stone,uint32_t((i*73u)&65535u));
   auto forwards=items;auto reverse=items;std::ranges::reverse(reverse);
   auto cf=colour.draw(forwards),cr=colour.draw(reverse),df=depth.draw(forwards),dr=depth.draw(reverse);
   std::vector<std::vector<uint8_t>> isolated;for(auto& item:items)isolated.push_back(depth.draw(std::span(&item,1)));
   for(auto [x,y]:points) {
    const size_t p=(size_t(y)*extent.width+x)*4;float zf,zr;std::memcpy(&zf,df.data()+p,4);std::memcpy(&zr,dr.data()+p,4);
    auto nearest=std::bit_cast<uint32_t>(zf);size_t tied=0;
    std::cout<<"point "<<x<<","<<y<<" forward RGB "<<int(cf[p])<<','<<int(cf[p+1])<<','<<int(cf[p+2])<<" reverse RGB "<<int(cr[p])<<','<<int(cr[p+1])<<','<<int(cr[p+2])<<" depth "<<std::setprecision(9)<<zf<<' '<<zr;
    const bool different=cf[p]!=cr[p]||cf[p+1]!=cr[p+1]||cf[p+2]!=cr[p+2];
    if(!different) {std::cout<<" no color difference on this device\n";continue;}
    if(std::bit_cast<uint32_t>(zf)!=std::bit_cast<uint32_t>(zr))throw std::runtime_error("Forward/reverse depth differs");
    for(size_t i=0;i<isolated.size();++i) {float z;std::memcpy(&z,isolated[i].data()+p,4);auto bits=std::bit_cast<uint32_t>(z);if(bits==nearest) {++tied;std::cout<<" item="<<i;}}
    std::cout<<" tied="<<tied<<'\n';if(tied<2)throw std::runtime_error("No exact masked depth tie");
   }
  }
  if(warnings)throw std::runtime_error("Vulkan validation warning");return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
