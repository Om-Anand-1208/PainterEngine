#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "render/CoverageMips.hpp"
#include <set>
#include <glm/gtc/matrix_transform.hpp>
int main(int argc,char** argv) {
 try {
  if(argc!=2)throw std::runtime_error("expected tree GLB");
  auto scene=loadGlb(argv[1]);std::set<uint32_t> images;
  for(const auto& item:scene.items) { const auto& m=scene.materials.material(item.material);if(m.alphaMode==AlphaMode::Mask)images.insert(scene.materials.texture(m.texture).image); }
  if(images.size()!=4)throw std::runtime_error("expected four independent sprig images");
  std::atomic_uint warnings{};
  { Window window(false);Device device;device.initialize(window,warnings);
    Diagnostic corrected(device);corrected.init(false,false,&scene,glm::mat4(1),false,false,{},0,glm::mat4(1),false,false,nullptr,true);
    Diagnostic ordinary(device);ordinary.init(false,false,&scene);
    bool better=false;
    for(auto id:images) {
     const auto& image=scene.materials.image(id);auto chain=foliage_mips::build({image.width,image.height,image.rgba});auto ref=foliage_mips::coverage(chain.levels[0]).fraction();
     for(uint32_t level=0;level<chain.levels.size();++level) {
      const auto& expected=chain.levels[level];auto gpu=corrected.readMip(id,level,expected.width,expected.height);auto raw=ordinary.readMip(id,level,expected.width,expected.height);
      if(gpu!=expected.rgba)throw std::runtime_error("GPU mip bytes do not match candidate");
      size_t a=0,b=0;for(size_t i=3;i<gpu.size();i+=4){a+=raw[i]>=128;b+=gpu[i]>=128;}
      size_t n=gpu.size()/4;double before=std::abs(double(a)/n-ref),after=std::abs(double(b)/n-ref);
      if(level>=2 && level<=7 && after+1e-9<before)better=true;
      std::cout<<"image="<<id<<" level="<<level<<" ordinary="<<a<<" candidate="<<b<<" total="<<n<<" target="<<ref<<"\n";
     }
    }
    if(!better)throw std::runtime_error("No selected mip improved vs Vulkan blits");
    auto id=*images.begin();TextureId tex=0;
    for(size_t i=0;i<scene.materials.materialCount();++i){const auto&m=scene.materials.material(i);if(scene.materials.texture(m.texture).image==id && m.alphaMode==AlphaMode::Mask){tex=m.texture;break;}}
    scene.materials.addMaterial({tex,{1,1,1,1},AlphaMode::Opaque});
    auto incompatibleId=*std::next(images.begin());TextureId incompatibleTex=0;
    for(size_t i=0;i<scene.materials.materialCount();++i){const auto&m=scene.materials.material(i);if(scene.materials.texture(m.texture).image==incompatibleId && m.alphaMode==AlphaMode::Mask){incompatibleTex=m.texture;break;}}
    scene.materials.addMaterial({incompatibleTex,{1,1,1,.5f},AlphaMode::Mask,.4f});
    Diagnostic shared(device);shared.init(false,false,&scene,glm::mat4(1),false,false,{},0,glm::mat4(1),false,false,nullptr,true);
    const auto& im=scene.materials.image(id);for(uint32_t level=0;level<ordinary.textures.mipLevels(id);++level){auto w=std::max(1u,im.width>>level),h=std::max(1u,im.height>>level);if(shared.readMip(id,level,w,h)!=ordinary.readMip(id,level,w,h))throw std::runtime_error("shared opaque image did not use ordinary mips");}
    const auto& other=scene.materials.image(incompatibleId);for(uint32_t level=0;level<ordinary.textures.mipLevels(incompatibleId);++level){auto w=std::max(1u,other.width>>level),h=std::max(1u,other.height>>level);if(shared.readMip(incompatibleId,level,w,h)!=ordinary.readMip(incompatibleId,level,w,h))throw std::runtime_error("incompatible cutoff/factor image did not use ordinary mips");}
    auto compatibleId=*std::next(images.begin(),2);const auto& compatible=scene.materials.image(compatibleId);
    for(uint32_t level=0;level<ordinary.textures.mipLevels(compatibleId);++level){auto w=std::max(1u,compatible.width>>level),h=std::max(1u,compatible.height>>level);if(shared.readMip(compatibleId,level,w,h)!=corrected.readMip(compatibleId,level,w,h))throw std::runtime_error("independent compatible image lost coverage policy");}
    std::cout<<"Shared opaque/mask and incompatible cutoff/factor images fall back to ordinary bytes; other images retained candidate policy\n";
    // The actual sprite on a diagnostic quad, using production color and shadow pipelines.
    ImportedScene sample;auto sprite=sample.materials.addImage(scene.materials.image(id));SamplerData sampler;sampler.minFilter=9987;sampler.wrapS=sampler.wrapT=33071;
    auto texture=sample.materials.addTexture({sprite,sampler});auto mask=sample.materials.addMaterial({texture,{1,1,1,1},AlphaMode::Mask,.5f,true});
    MeshData quad;quad.vertices={{{-1,-1,.5},{0,0,1},{1,1,1},{0,0}},{{1,-1,.5},{0,0,1},{1,1,1},{1,0}},{{1,1,.5},{0,0,1},{1,1,1},{1,1}},{{-1,1,.5},{0,0,1},{1,1,1},{0,1}}};quad.indices={0,2,1,0,3,2};
    sample.meshes.add(quad,"sprite quad",true);
    auto magnified=quad;for(auto& v:magnified.vertices)v.uv*=4.f;sample.meshes.add(magnified,"sprite minified",true);
    LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};glm::mat4 lp(1);lp[2][2]=-1;lp[3][2]=1;
    for(uint32_t size:{512u,1024u})for(bool policy:{false,true}) {
      Diagnostic test(device);test.init(false,false,&sample,glm::mat4(1),false,true,light,size,lp,false,false,nullptr,policy);
      DrawItem back{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1,0,0,1)},0};
      DrawItem front{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f)),glm::vec4(1)},mask};
      std::array<DrawItem,2> draws{back,front};auto count=[](const auto& p){size_t n=0;for(size_t i=1;i<p.size();i+=4)n+=p[i]>10;return n;};
      auto color=count(test.draw(draws));front.mesh=1;draws={back,front};auto far=count(test.draw(draws));
      DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};DrawItem caster{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1)},mask};draws={receiver,caster};test.draw(draws);size_t retained=0;
      for(int y=0;y<8;++y)for(int x=0;x<8;x+=2){auto d=test.shadowDepth(size,int(size*(x+.5)/8),int(size*(y+.5)/8),int(size*(x+1.5)/8),int(size*(y+.5)/8));for(float v:d)retained+=v<.4f;}
      std::cout<<"sprite projected policy="<<(policy?"coverage":"ordinary")<<" shadow="<<size<<" color="<<color<<"/256 far="<<far<<"/256 shadow-depth="<<retained<<"/64\n";
    }
    int injected=0;
    for(int point=1;point<=30;++point) {
      VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};ci.queueFamilyIndex=device.graphicsFamily;VkCommandPool pool{};check(vkCreateCommandPool(device.logical,&ci,nullptr,&pool),"failure pool");
      try {Textures t(device);t.setDiagnosticFailpoint(point);t.initialize(sample.materials,pool,true);} catch(const std::runtime_error& e) {if(std::string(e.what()).find("Injected")==std::string::npos){vkDestroyCommandPool(device.logical,pool,nullptr);throw;}++injected;}
      vkDestroyCommandPool(device.logical,pool,nullptr);
    }
    if(injected<20)throw std::runtime_error("Insufficient coverage upload failure points");
    std::cout<<"coverage upload injected failures cleaned: "<<injected<<"\n";
  }
  if(warnings)throw std::runtime_error("Vulkan validation messages");
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
