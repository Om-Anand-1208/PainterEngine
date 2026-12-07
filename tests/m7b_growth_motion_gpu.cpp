#define LIGHT_DIAGNOSTIC
#define GROWTH_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include "scene/ShadowProjection.hpp"
#include <bit>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <glm/gtc/constants.hpp>

void writeMask(const std::filesystem::path& path,const std::vector<uint8_t>& full,const std::vector<uint8_t>& leaf,const std::vector<uint8_t>& opaque) {
 std::ofstream file(path,std::ios::binary);file<<"P5\n"<<extent.width<<" "<<extent.height<<"\n255\n";
 size_t count=0;
 for(size_t p=0;p<full.size();p+=4){float a,b,c;std::memcpy(&a,full.data()+p,4);std::memcpy(&b,leaf.data()+p,4);std::memcpy(&c,opaque.data()+p,4);uint8_t value=(b>.2f && b<1.f && std::bit_cast<uint32_t>(a)==std::bit_cast<uint32_t>(b) && std::bit_cast<uint32_t>(c)!=std::bit_cast<uint32_t>(b))?255:0;count+=value!=0;file.put(char(value));}
 if(!file || !count)throw std::runtime_error("empty or unwritable foreground mask");
}
void writeBeauty(const std::filesystem::path& path,const std::vector<uint8_t>& pixels) {
 std::ofstream file(path,std::ios::binary);file<<"P6\n"<<extent.width<<" "<<extent.height<<"\n255\n";
 for(size_t p=0;p<pixels.size();p+=4)file.write(reinterpret_cast<const char*>(pixels.data()+p),3);
 if(!file)throw std::runtime_error("unwritable beauty frame");
}
std::string name(int frame){std::ostringstream s;s<<std::setw(3)<<std::setfill('0')<<frame;return s.str();}
glm::mat4 cameraAt(int frame,int frames) {
 double t=double(frame)/double(frames-1),a=glm::pi<double>()*.9*t,d=7+14*std::pow(std::sin(glm::pi<double>()*t),2);
 Camera camera;camera.setView({float(d*std::sin(a)),float(3.5+2*std::sin(glm::pi<double>()*t)),float(d*std::cos(a))},{0,3.7f,0});return Camera::projection(float(extent.width)/extent.height)*camera.view();
}
void setCamera(Diagnostic& d,glm::mat4 vp,LightConfig light){FrameUniform uniform=makeFrameUniform(vp,light);uniform.lightViewProjection=d.lightMatrix;d.uniform.write(std::as_bytes(std::span(&uniform,1)));}
int main(int argc,char** argv) {
 try {
  if(argc!=4)throw std::runtime_error("usage: growth_motion_gpu tree.glb output-directory frames");
  int frames=std::stoi(argv[3]);if(frames<2 || frames>240)throw std::runtime_error("frames must be in [2,240]");
  auto scene=loadGlb(argv[1]);std::vector<DrawItem> all,leaves,opaque;bool seenLeaf=false;
  for(const auto& item:scene.items){DrawItem d{item.mesh,item.object,item.material};all.push_back(d);if(scene.materials.material(item.material).alphaMode==AlphaMode::Mask){leaves.push_back(d);seenLeaf=true;}else{if(seenLeaf)throw std::runtime_error("opaque items must precede leaves for winning mask");opaque.push_back(d);}}
  if(leaves.empty() || opaque.empty())throw std::runtime_error("leaf and opaque geometry required");std::atomic_uint warnings{};
  {Window window(false);Device device;device.initialize(window,warnings);LightConfig light;auto projection=shadowProjection(scene.meshes,all,light.direction);
   for(bool policy:{false,true}) {
    auto dir=std::filesystem::path(argv[2])/(policy?"coverage":"ordinary");std::filesystem::create_directories(dir/"masks");std::filesystem::create_directories(dir/"beauty");
    Diagnostic depth(device);depth.init(false,false,&scene,cameraAt(0,frames),true,true,light,0,projection,false,false,nullptr,policy);
    Diagnostic color(device);color.init(false,false,&scene,cameraAt(0,frames),false,true,light,512,projection,false,false,nullptr,policy);
    for(int frame=0;frame<frames;++frame){auto vp=cameraAt(frame,frames);setCamera(depth,vp,light);setCamera(color,vp,light);
     auto full=depth.draw(all),leaf=depth.draw(leaves),solid=depth.draw(opaque);if(frame==0 && (full!=depth.draw(all)||leaf!=depth.draw(leaves)||solid!=depth.draw(opaque)))throw std::runtime_error("static depth result changed");
     writeMask(dir/"masks"/(name(frame)+".pgm"),full,leaf,solid);writeBeauty(dir/"beauty"/(name(frame)+".ppm"),color.draw(all));
    }
    std::cout<<"policy="<<(policy?"coverage":"ordinary")<<" frames="<<frames<<" static depth repeat matched\n";
   }
   for(uint32_t size:{512u,1024u})for(bool policy:{false,true}) {
    Diagnostic shadow(device);shadow.init(false,false,&scene,cameraAt(0,frames),false,true,light,size,projection,false,false,nullptr,policy);
    for(int phase=0;phase<2;++phase){LightConfig moved=light;if(phase)moved.direction={.55f,.7f,-.45f};shadow.lightMatrix=shadowProjection(scene.meshes,all,moved.direction);setCamera(shadow,cameraAt(0,frames),moved);shadow.draw(leaves);size_t occupied=0;
     for(int y=0;y<8;++y)for(int x=0;x<8;x+=2){auto z=shadow.shadowDepth(size,int(size*(x+.5)/8),int(size*(y+.5)/8),int(size*(x+1.5)/8),int(size*(y+.5)/8));for(float value:z)occupied+=value<.9999f;}
     std::cout<<"shadow="<<size<<" policy="<<(policy?"coverage":"ordinary")<<" light="<<phase<<" projected foliage samples="<<occupied<<"/64\n";
    }
   }
  }
  if(warnings)throw std::runtime_error("Vulkan validation warning");
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
