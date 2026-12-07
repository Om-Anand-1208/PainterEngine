#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <fstream>
#include <glm/gtc/matrix_transform.hpp>
int main(int argc,char** argv) {
    try {
        if(argc != 3) throw std::runtime_error("expected tree GLB and output directory");
        auto scene=loadGlb(argv[1]);
        uint32_t image=0; bool found=false; size_t leafIndex=0;
        for(size_t index=0; index<scene.items.size(); ++index) {
            const auto& item=scene.items[index];
            const auto& m=scene.materials.material(item.material);
            if(m.alphaMode==AlphaMode::Mask) { image=scene.materials.texture(m.texture).image; leafIndex=index; found=true; break; }
        }
        if(!found) throw std::runtime_error("no masked atlas");
        const auto& source=scene.materials.image(image);
        if(source.width!=1024 || source.height!=1024) throw std::runtime_error("unexpected atlas dimensions");
        std::atomic_uint warnings{};
        { Window window(false); Device device; device.initialize(window,warnings);
          Diagnostic d(device); d.init(false,false,&scene);
          std::filesystem::create_directories(argv[2]);
          auto levels=d.textures.mipLevels(image);
          if(levels!=11) throw std::runtime_error("unexpected atlas mip count");
          for(uint32_t level=0;level<levels;++level) {
              uint32_t width=std::max(1u,source.width>>level),height=std::max(1u,source.height>>level);
              auto bytes=d.readMip(image,level,width,height); size_t count=0;
              std::vector<uint8_t> alpha; alpha.reserve(size_t(width)*height);
              for(size_t i=3;i<bytes.size();i+=4) { alpha.push_back(bytes[i]); if(bytes[i]>=128) ++count; }
              if(level==0) for(size_t i=0;i<bytes.size();++i) if(bytes[i]!=source.rgba[i]) throw std::runtime_error("atlas base mismatch");
              std::ofstream out(std::filesystem::path(argv[2])/("alpha-"+std::to_string(level)+".bin"),std::ios::binary);
              out.write(reinterpret_cast<const char*>(alpha.data()),alpha.size()); if(!out) throw std::runtime_error("write failed");
              std::cout<<level<<","<<width<<","<<height<<","<<count<<","<<alpha.size()<<"\n";
          }
          std::swap(scene.items[0],scene.items[leafIndex]);
          LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
          glm::mat4 lp(1); lp[2][2]=-1; lp[3][2]=1;
          for(uint32_t size:{512u,1024u}) {
              Diagnostic sample(device); sample.init(false,false,nullptr,glm::mat4(1),false,true,light,size,lp,false,false,&scene);
              DrawItem back{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1,0,0,1)},0};
              DrawItem front{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f)),glm::vec4(1)},sample.maskMip};
              std::array<DrawItem,2> draws{back,front};
              auto count=[&](const auto& pixels){size_t kept=0; for(size_t i=1;i<pixels.size();i+=4) if(pixels[i]>10) ++kept; return kept;};
              auto nearCount=count(sample.draw(draws));
              front.mesh=6; draws={back,front}; auto minifiedCount=count(sample.draw(draws));
              std::cout<<"atlas color samples shadow-size="<<size<<" normal="<<nearCount<<"/256 minified="<<minifiedCount<<"/256\n";
              if(!nearCount || nearCount==256) throw std::runtime_error("atlas color did not contain both holes and leaves");
              DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
              DrawItem caster{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1)},sample.maskMip};
              draws={receiver,caster}; sample.draw(draws); size_t retained=0;
              for(int y=0;y<8;++y) for(int x=0;x<8;x+=2) {
                  auto depth=sample.shadowDepth(size,int(size*(x+.5)/8),int(size*(y+.5)/8),int(size*(x+1.5)/8),int(size*(y+.5)/8));
                  for(float value:depth) if(value<.4f) ++retained;
              }
              std::cout<<"atlas shadow projected samples size="<<size<<" retained="<<retained<<"/64\n";
              if(!retained || retained==64) throw std::runtime_error("atlas shadow did not contain both holes and leaves");
          }
        }
        if(warnings) throw std::runtime_error("Vulkan validation warnings/errors");
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
