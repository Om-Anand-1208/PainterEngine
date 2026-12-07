#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
int main(int,char**){try{std::atomic_uint warnings{};{Window window(false);Device device;device.initialize(window,warnings);Diagnostic test(device);test.init(true,true);
 // The reference uses linear min/mag (9729), which clamps its nearest mip choice to base.
 DrawItem sample{4,{glm::mat4(1),glm::vec4(1,1,1,1)},test.filterMaterials.at(7)};auto base=test.draw(std::span(&sample,1));expect(base,8,8,{255,0,0,255},3);
 sample.material=test.filterMaterials.at(11);auto mip=test.draw(std::span(&sample,1));expect(mip,8,8,{188,188,188,255},3);
 std::cout<<"PASS sampler min/mag 9729 explicit LOD 1 samples base; 9987 samples averaged mip\n";}if(warnings)throw std::runtime_error("Vulkan validation warnings");
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
