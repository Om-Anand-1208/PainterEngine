#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
int main(int argc,char** argv) {
 try {if(argc!=2)throw std::runtime_error("fixture required");std::atomic_uint warnings{};
  {auto fixture=loadGlb(argv[1]);Window window(false);Device device;device.initialize(window,warnings);
   LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};glm::mat4 lp(1);lp[2][2]=-1;lp[3][2]=1;
   for(int mode=0;mode<7;++mode) {
    bool shadow=mode==2 || mode==4 || mode==6, art=mode>=3, hybrid=mode>=5, lighting=mode!=0;
    Diagnostic test(device);test.init(false,false,nullptr,glm::mat4(1),false,lighting,light,shadow?512:0,lp,art,hybrid,&fixture);
    DrawItem back{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1,0,0,1)},0};
    DrawItem front{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f)),glm::vec4(1)},test.maskMaterial};
    std::array<DrawItem,2> items{back,front};auto c=test.draw(items);auto p=[&](int x,int y,int channel){return c[(y*16+x)*4+channel];};
    if(p(2,2,1)>10 || p(6,2,1)>10 || p(10,2,1)<40 || p(14,2,1)<40)throw std::runtime_error("Mode coverage failed");
    std::ranges::reverse(items);if(test.draw(items)!=c)throw std::runtime_error("Mode draw order changed");
    if(art) {
      for(auto preset:{ArtPreset::Stone,ArtPreset::Foliage,ArtPreset::Wood}) {
        front.art=makeArtPreset(preset,17);front.art.scales.z=4;items={back,front};c=test.draw(items);
        if(p(2,2,1)>10 || p(6,2,1)>10 || p(10,2,1)<20 || p(14,2,1)<20)throw std::runtime_error("Styled profile changed coverage");
      }
      front.art=ArtProfile{};
      std::cout<<"non-neutral stone, foliage and wood preserve mask coverage\n";
    }
    front.material=test.maskHalf;items={back,front};c=test.draw(items);
    if(p(10,2,1)>10 || p(14,2,1)<40)throw std::runtime_error("Mode factor/cutoff failed");
    front.material=test.maskMaterial;
    auto rear=glm::translate(glm::mat4(1),glm::vec3(0,0,.8f))*glm::rotate(glm::mat4(1),glm::radians(180.f),glm::vec3(0,1,0));
    front.object.model=rear;items={back,front};c=test.draw(items);if(p(2,2,1)>10)throw std::runtime_error("Single-sided backface rendered");
    front.material=test.maskDouble;items={back,front};c=test.draw(items);if(p(2,2,1)<40 || p(14,2,1)>10)throw std::runtime_error("Double-sided MASK backface failed");
    if(mode==1) expect(c,2,2,{218,203,188,255},3);
    front.material=test.whiteDouble;items={back,front};c=test.draw(items);if(p(2,2,1)<40)throw std::runtime_error("Double-sided opaque backface failed");
    front.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f))*glm::scale(glm::mat4(1),glm::vec3(-1,1,1));
    front.material=test.maskMaterial;items={back,front};c=test.draw(items);if(p(2,2,1)>10)throw std::runtime_error("Reflected single-sided winding changed");
    front.material=test.maskDouble;items={back,front};c=test.draw(items);if(p(2,2,1)<40)throw std::runtime_error("Reflected double-sided coverage failed");
    std::cout<<"mode "<<mode<<" front/back coverage, normals and order passed\n";
    if(shadow) {
      DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
      DrawItem caster{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,1.2f))*glm::rotate(glm::mat4(1),glm::radians(180.f),glm::vec3(0,1,0)),glm::vec4(1)},test.maskDouble};
      items={receiver,caster};test.draw(items);auto d=test.shadowDepth(512,64,64,448,64);
      std::cout<<"double-sided shadow depths "<<d[0]<<" "<<d[1]<<'\n';
      if(std::abs(d[0]-.3f)>.00003f || std::abs(d[1]-.5f)>.00003f)throw std::runtime_error("Double-sided shadow holes failed");
    }
    if(mode==1) {
      front.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f));front.mesh=0;front.material=test.maskMip;items={back,front};c=test.draw(items);int nearKept=0;for(int y=0;y<16;++y)for(int x=0;x<16;++x)if(c[(y*16+x)*4+1]>10)++nearKept;
      front.mesh=6;items={back,front};c=test.draw(items);int kept=0;for(int y=0;y<16;++y)for(int x=0;x<16;++x)if(c[(y*16+x)*4+1]>10)++kept;
      std::cout<<"implicit base/minified retained "<<nearKept<<"/256 and "<<kept<<"/256 samples; coverage not preserved by policy\n";
    }
   }
  }if(warnings)throw std::runtime_error("validation warnings");return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
