#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
int main(){try{
 std::atomic_uint warnings{};
 {
  Window window(false);Device device;device.initialize(window,warnings);
  for(uint32_t size:{512u,1024u}){
   LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
   glm::mat4 lm(1);lm[2][2]=-1;lm[3][2]=1;
   Diagnostic hard(device),soft(device),hard2(device);
   hard.init(false,false,nullptr,glm::mat4(1),false,true,light,size,lm);
   soft.init(false,false,nullptr,glm::mat4(1),false,true,light,size,lm,false,false,nullptr,false,false,true);
   hard2.init(false,false,nullptr,glm::mat4(1),false,true,light,size,lm);
   DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};DrawItem blocker=receiver;
   size_t partial=0,difference=0;
   for(int step=0;step<40;++step){
    float shift=(float(step)-20.f)*.0005f;
    blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(shift,0,.2f)),glm::vec3(.1875f,.1875f,1));
    std::array<DrawItem,2> objects{receiver,blocker};auto a=hard.draw(objects),b=soft.draw(objects);
    if(step==0 && hard2.draw(objects)!=a)throw std::runtime_error("hard disabled path differs");
    for(size_t i=0;i<a.size();i+=4){if(a[i]!=b[i]||a[i+1]!=b[i+1]||a[i+2]!=b[i+2])++difference;if(b[i]>95 && b[i]<210)++partial;}
   }
   if(!difference || !partial)throw std::runtime_error("no measured fractional PCF pixels");
   std::cout<<"PCF size="<<size<<" changed="<<difference<<" fractional="<<partial<<" hard identity=pass\n";
   auto fixture=loadGlb(PAINTER_MASK_FIXTURE);
   Diagnostic masked(device);masked.init(false,false,nullptr,glm::mat4(1),false,true,light,size,lm,false,false,&fixture,false,false,true);
   DrawItem maskedCaster{0,{glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec4(1)},masked.maskMaterial};
   std::array<DrawItem,2> maskedItems{receiver,maskedCaster};auto maskedPixels=masked.draw(maskedItems);
   for(int i=0;i<4;++i){
    int x=2+4*i,y=2;auto depth=masked.shadowDepth(size,int(size*x/16),int(size*y/16),int(size*x/16),int(size*y/16));
    if(std::abs(depth[0]-(i<2?.5f:.3f))>.00003f)throw std::runtime_error("PCF masked shadow depth changed");
    expect(maskedPixels,x,y,i<2?std::array<int,4>{218,203,188,255}:std::array<int,4>{89,124,149,255},3);
   }
   std::cout<<"PCF MASK depth and receiver checks pass at "<<size<<'\n';
  }
  {
   LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
   glm::mat4 outside(1);outside[3][0]=3;
   Diagnostic soft(device);soft.init(false,false,nullptr,glm::mat4(1),false,true,light,512,outside,false,false,nullptr,false,false,true);
   DrawItem white{0,{glm::mat4(1),glm::vec4(1)},0};
   expect(soft.draw(std::span(&white,1)),8,8,{218,203,188,255},3);
   std::cout<<"PCF out-of-bounds remains lit\n";
  }
  {
   LightConfig light{{1,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
   glm::mat4 moved(1);moved[2][2]=-1;moved[3][2]=1;moved[2][0]=2;moved[3][0]=-1;
   Diagnostic soft(device);soft.init(false,false,nullptr,glm::mat4(1),false,true,light,512,moved,false,false,nullptr,false,false,true);
   DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};DrawItem blocker=receiver;
   blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
   std::array<DrawItem,2> objects{receiver,blocker};auto pixels=soft.draw(objects);
   expect(pixels,8,8,{192,185,177,255},3);expect(pixels,11,8,{89,124,149,255},3);
   std::cout<<"PCF moved light interior checks pass\n";
  }
  {
   LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
   Diagnostic standard(device),anime(device);
   standard.init(false,false,nullptr,glm::mat4(1),false,true,light);
   anime.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),false,false,nullptr,false,false,false,true);
   DrawItem grey{0,{glm::mat4(1),glm::vec4(1)},2};
   auto a=standard.draw(std::span(&grey,1)),b=anime.draw(std::span(&grey,1));
   if(a==b)throw std::runtime_error("anime specialization produced no change");
   // Mid-gray source is sRGB decoded before the bounded linear-light ramp.
   const float v=std::pow((128.f/255.f+.055f)/1.055f,2.4f);
   const float t=std::clamp((v-.04f)/.76f,0.f,1.f), sm=t*t*(3.f-2.f*t);
   const float value=.65f*v+.35f*sm;
   auto srgb=[](float x){return x<=.0031308f?12.92f*x:1.055f*std::pow(x,1.f/2.4f)-.055f;};
   std::array<int,4> expected{int(std::lround(srgb(value*.7f)*255)),int(std::lround(srgb(value*.6f)*255)),int(std::lround(srgb(value*.5f)*255)),255};
   expect(b,8,8,expected,3);
   std::cout<<"Anime linear ramp GPU matches CPU within 3/255; legacy differs as expected\n";
  }
 }
 if(warnings)throw std::runtime_error("validation warning or error");return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
