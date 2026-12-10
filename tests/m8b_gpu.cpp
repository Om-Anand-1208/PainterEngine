#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>

static void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
static void setFrame(Diagnostic& d,LightConfig light,m8b::Effects effects,glm::vec4 splash={0,0,10,0}) {
    auto frame=makeFrameUniform(glm::mat4(1),light); frame.lightViewProjection=d.lightMatrix;
    m8a::Config config;config.enabled=true;config.density=0;
    glm::mat4 inverse(1);std::array<float,16> m{};std::copy_n(glm::value_ptr(inverse),16,m.begin());
    frame.environment=m8a::makeTail(config,{0,-.5f,-2},m);frame.effects=m8b::validated(effects);frame.lakeSplash=splash;frame.lakeWind.w=effects.phase;
    d.uniform.write(std::as_bytes(std::span(&frame,1)));
}
static int pixel(const std::vector<uint8_t>& p,int x,int y,int c){return p[(y*16+x)*4+c];}
int main(){
 try{
  std::atomic_uint messages{};
  {
   Window window(false); Device device; device.initialize(window,messages);
   LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
   Diagnostic d(device);d.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),false,false,nullptr,false,true);
   DrawItem opaque{0,{glm::mat4(1),glm::vec4(1)},0};
   setFrame(d,light,{0,0,0,0});auto sky=d.draw({});auto plain=d.draw(std::span(&opaque,1));
   setFrame(d,light,{0,1,0,0});auto clouds=d.draw({});
   int skyChanged=0;for(size_t i=0;i<sky.size();i+=4)if(!std::equal(sky.begin()+i,sky.begin()+i+3,clouds.begin()+i))++skyChanged;
   require(skyChanged>0,"clouds did not affect sky");require(d.draw(std::span(&opaque,1))==plain,"clouds changed opaque foreground");
   require(d.draw({})==clouds,"fixed cloud phase nondeterministic");
   setFrame(d,light,{0,0,1,0});require(d.draw(std::span(&opaque,1))==plain,"water altered untagged geometry");
   auto water=opaque;water.water=true;auto w0=d.draw(std::span(&water,1));require(w0!=plain,"water shading did not change tagged surface");
   Diagnostic explicitLod(device);explicitLod.init(false,true,nullptr,glm::mat4(1),false,true,light);
   setFrame(explicitLod,light,{0,0,1,0});
   require(explicitLod.draw(std::span(&water,1))==explicitLod.draw(std::span(&opaque,1)),"water affected explicit-LOD diagnostic");
   require(d.draw(std::span(&water,1))==w0,"fixed water phase nondeterministic");
   setFrame(d,light,{.2f,0,1,0});auto w1=d.draw(std::span(&water,1));require(w1!=w0,"water did not animate");
   setFrame(d,light,{m8b::tau,0,1,0});auto wrap=d.draw(std::span(&water,1));int maxWrap=0;for(size_t i=0;i<w0.size();++i)maxWrap=std::max(maxWrap,std::abs(int(w0[i])-int(wrap[i])));require(maxWrap<=1,"water phase wrap changed output");
   auto lake=water;lake.lakeWater=true;setFrame(d,light,{0,0,1,1});auto lake0=d.draw(std::span(&lake,1));require(lake0!=w0,"jungle water did not select its own shading");
   require(d.draw(std::span(&lake,1))==lake0,"fixed lake phase nondeterministic");
   setFrame(d,light,{m8b::tau,0,1,1});auto lakeWrap=d.draw(std::span(&lake,1));int lakeDelta=0;for(size_t i=0;i<lake0.size();++i)lakeDelta=std::max(lakeDelta,std::abs(int(lake0[i])-int(lakeWrap[i])));require(lakeDelta<=1,"lake phase wrap changed output");
   setFrame(d,light,{0,0,1,1},{0,0,.35f,1});auto splash=d.draw(std::span(&lake,1));require(splash!=lake0,"lake entry ripple did not affect rendered pixels");
   setFrame(d,light,{0,0,1,2});auto submergedSky=d.draw({});require(submergedSky!=sky,"underwater background did not change");
   setFrame(d,light,{0,0,1,3});auto r4Sky=d.draw({});auto r4Water=d.draw(std::span(&lake,1));
   require(r4Sky==sky,"R4 above-water sky incorrectly tinted");require(r4Water!=lake0,"R4 water did not select its own shading");
   setFrame(d,light,{.2f,0,1,3});auto r4Animated=d.draw(std::span(&lake,1));require(r4Animated!=r4Water,"R4 water did not animate");
   setFrame(d,light,{m8b::tau,0,1,3});auto r4Wrap=d.draw(std::span(&lake,1));int r4Delta=0;for(size_t i=0;i<r4Water.size();++i)r4Delta=std::max(r4Delta,std::abs(int(r4Water[i])-int(r4Wrap[i])));require(r4Delta<=1,"R4 phase wrap changed output");
   setFrame(d,light,{0,0,1,4});auto r4SubmergedSky=d.draw({});require(r4SubmergedSky==submergedSky,"R4 underwater sky incorrect");
   auto front=opaque;front.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,-.2f)),glm::vec3(.25f,.25f,1));
   std::array<DrawItem,2> withFront{water,front};auto both=d.draw(withFront);auto frontOnly=d.draw(std::span(&front,1));
   for(int c=0;c<4;++c)require(pixel(both,8,8,c)==pixel(frontOnly,8,8,c),"water overrode foreground depth");
   glm::mat4 lm(1);lm[2][2]=-1;lm[3][2]=1;lm[2][0]=2;lm[3][0]=-1;
   Diagnostic shadow(device);shadow.init(false,false,nullptr,glm::mat4(1),false,true,light,512,lm,false,false,nullptr,false,true);
   setFrame(shadow,light,{0,0,1,0});auto noBlocker=shadow.draw(std::span(&water,1));auto emptyDepth=shadow.shadowDepth(512);
   require(emptyDepth[0]>.999f && emptyDepth[1]>.999f,"tagged water cast shadow");
   auto blocker=opaque;blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
   std::array<DrawItem,2> pair{water,blocker};auto blocked=shadow.draw(pair);int before=0,after=0;for(int c=0;c<3;++c){before+=pixel(noBlocker,11,8,c);after+=pixel(blocked,11,8,c);}
   require(after<before,"water did not receive blocker shadow");
   std::cout<<"PASS clouds sky pixels="<<skyChanged<<", water fixed/animated/phase-wrap max="<<maxWrap<<", depth and shadow water RGB sums "<<before<<" -> "<<after<<"\n";
  }
  require(messages.load()==0,"Vulkan validation message");return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
