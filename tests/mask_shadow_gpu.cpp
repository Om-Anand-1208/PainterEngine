#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
#include <fstream>
int main(int argc,char** argv) {
 try { if(argc!=2) throw std::runtime_error("fixture required");std::atomic_uint warnings{};
  { auto fixture=loadGlb(argv[1]);Window window(false);Device device;device.initialize(window,warnings);
   for(uint32_t size:{512u,1024u}) {
    LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
    glm::mat4 lp(1);lp[2][2]=-1;lp[3][2]=1;
    Diagnostic test(device);test.init(false,false,nullptr,glm::mat4(1),false,true,light,size,lp,false,false,&fixture);
    DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
    DrawItem caster{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1)},test.maskMaterial};
    std::array<DrawItem,2> objects{receiver,caster};auto pixels=test.draw(objects);
    if(size==512) { std::ofstream image("mask-shadow.ppm",std::ios::binary);image<<"P6\n16 16\n255\n";for(size_t i=0;i<pixels.size();i+=4) image.write(reinterpret_cast<const char*>(pixels.data()+i),3); }
    for(int i=0;i<4;++i) {
      int x=2+4*i,y=2;auto d=test.shadowDepth(size,int(size*x/16),int(size*y/16),int(size*x/16),int(size*y/16));
      std::cout<<"size "<<size<<" alpha-column "<<i<<" shadow depth "<<d[0]<<" RGB "<<int(pixels[(y*16+x)*4])<<","<<int(pixels[(y*16+x)*4+1])<<","<<int(pixels[(y*16+x)*4+2])<<'\n';
      if(std::abs(d[0]-(i<2?.5f:.3f))>.00003f)throw std::runtime_error("Incorrect masked shadow depth");
      if(i<2) expect(pixels,x,y,{218,203,188,255},3); else expect(pixels,x,y,{89,124,149,255},3);
    }
    std::ranges::reverse(objects);if(test.draw(objects)!=pixels)throw std::runtime_error("Shadow order changed");
    caster.material=test.maskHalf;objects={receiver,caster};pixels=test.draw(objects); auto a=test.shadowDepth(size,int(size*10/16),int(size*2/16),int(size*14/16),int(size*2/16));
    if(std::abs(a[0]-.5f)>.00003f||std::abs(a[1]-.3f)>.00003f) throw std::runtime_error("Factor/equality shadow failed");
    std::cout<<"factor .5: 128 depth "<<a[0]<<", 255 depth "<<a[1]<<'\n';
    caster.material=test.maskWhite;objects={receiver,caster};test.draw(objects);a=test.shadowDepth(size,int(size*2/16),int(size*2/16),int(size*6/16),int(size*2/16));
    if(std::abs(a[0]-.3f)>.00003f||std::abs(a[1]-.3f)>.00003f) throw std::runtime_error("White fallback shadow failed");
    caster.material=test.maskOpaque;objects={receiver,caster};test.draw(objects);a=test.shadowDepth(size,int(size*2/16),int(size*2/16),int(size*6/16),int(size*2/16));
    if(std::abs(a[0]-.3f)>.00003f||std::abs(a[1]-.3f)>.00003f) throw std::runtime_error("Opaque alpha incorrectly discarded");
    caster.material=test.maskMaterial;caster.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,1.2f))*glm::rotate(glm::mat4(1),glm::radians(180.f),glm::vec3(0,1,0));objects={receiver,caster};test.draw(objects);a=test.shadowDepth(size,int(size*2/16),int(size*2/16),int(size*14/16),int(size*2/16));
    if(std::abs(a[0]-.5f)>.00003f||std::abs(a[1]-.5f)>.00003f)throw std::runtime_error("Masked back-face shadow was not culled");
    caster.object.model=glm::translate(glm::mat4(1),glm::vec3(3,0,.2f));objects={receiver,caster};pixels=test.draw(objects);expect(pixels,10,2,{218,203,188,255},3);
    glm::mat4 movedCamera(1);movedCamera[3][0]=.25f;
    Diagnostic moved(device);moved.init(false,false,nullptr,movedCamera,false,true,light,size,lp,false,false,&fixture);
    caster.material=moved.maskMaterial;caster.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,.2f));objects={receiver,caster};pixels=moved.draw(objects);expect(pixels,4,2,{218,203,188,255},3);expect(pixels,12,2,{89,124,149,255},3);
    glm::mat4 movedLight=lp;movedLight[3][0]=.25f;
    Diagnostic shifted(device);shifted.init(false,false,nullptr,glm::mat4(1),false,true,light,size,movedLight,false,false,&fixture);
    caster.material=shifted.maskMaterial;objects={receiver,caster};pixels=shifted.draw(objects);expect(pixels,2,2,{218,203,188,255},3);expect(pixels,10,2,{89,124,149,255},3);
    auto shiftedDepth=shifted.shadowDepth(size,int(size*4/16),int(size*2/16),int(size*12/16),int(size*2/16));
    if(std::abs(shiftedDepth[0]-.5f)>.00003f||std::abs(shiftedDepth[1]-.3f)>.00003f)throw std::runtime_error("Moved light shadow failed");
    receiver.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,.2f));receiver.object.tint={1,0,0,1};caster.object.model=glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f));objects={receiver,caster};pixels=shifted.draw(objects);
    if(pixels[(2*16+2)*4+1]>10 || pixels[(2*16+14)*4+1]<70)throw std::runtime_error("MASK color in shadow mode failed");
    std::cout<<"White fallback, opaque alpha-zero, moved caster/camera/light, shadow-mode color passed\n";
   }
  } if(warnings)throw std::runtime_error("validation warning");return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
