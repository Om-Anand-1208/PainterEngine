// Production-pipeline depth diagnostic adapted from the supplied reference draft.
// Build low, 4x and 8x variants; the optional color capture uses the same views.
#define LIGHT_DIAGNOSTIC
#ifdef PAINTER_REFERENCE_8X
#define GROWTH_REFERENCE_8X
#elif defined(PAINTER_REFERENCE_HIGH)
#define GROWTH_REFERENCE_DIAGNOSTIC
#else
#define GROWTH_DIAGNOSTIC
#endif
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include <bit>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <glm/gtc/constants.hpp>
namespace {
std::string frameName(int frame){std::ostringstream s;s<<std::setw(3)<<std::setfill('0')<<frame;return s.str()+".pgm";}
glm::mat4 referenceCamera(int frame,int frames){
    const double t=double(frame)/double(frames-1),a=glm::pi<double>()*.9*t,d=7+14*std::pow(std::sin(glm::pi<double>()*t),2);
    Camera camera;camera.setView({float(d*std::sin(a)),float(3.5+2*std::sin(glm::pi<double>()*t)),float(d*std::cos(a))},{0,3.7f,0});
    return Camera::projection(float(extent.width)/extent.height)*camera.view();
}
void colorFile(const std::filesystem::path& file,const std::vector<uint8_t>& pixels){
    std::ofstream out(file,std::ios::binary);out<<"P6\n"<<extent.width<<' '<<extent.height<<"\n255\n";
    for(size_t i=0;i<pixels.size();i+=4)out.write(reinterpret_cast<const char*>(pixels.data()+i),3);
    if(!out)throw std::runtime_error("color write failed");
}
void maskFile(const std::filesystem::path& file,const std::vector<uint8_t>& full,const std::vector<uint8_t>& leaf,const std::vector<uint8_t>& solid){
    if(full.size()!=size_t(extent.width)*extent.height*4||leaf.size()!=full.size()||solid.size()!=full.size())throw std::runtime_error("readback size mismatch");
    std::ofstream out(file,std::ios::binary);out<<"P5\n"<<extent.width<<' '<<extent.height<<"\n255\n";
    for(size_t p=0;p<full.size();p+=4){float a,b,c;std::memcpy(&a,full.data()+p,4);std::memcpy(&b,leaf.data()+p,4);std::memcpy(&c,solid.data()+p,4);
        // Same winning-depth classification as the existing v5 motion test.
        const bool wins=b>.2f&&b<1.f&&std::bit_cast<uint32_t>(a)==std::bit_cast<uint32_t>(b)&&std::bit_cast<uint32_t>(c)!=std::bit_cast<uint32_t>(b);
        out.put(wins?char(255):char(0));}
    if(!out)throw std::runtime_error("mask write failed");
}
}
int main(int argc,char** argv){
    try{
        if(argc!=4 && argc!=5)throw std::runtime_error("usage: reference_gpu tree.glb output-directory frames [--color]");
        const bool withColor=argc==5 && std::string(argv[4])=="--color";if(argc==5 && !withColor)throw std::runtime_error("unknown diagnostic flag");
        int frames=std::stoi(argv[3]);if(frames<2||frames>240)throw std::runtime_error("frames out of bounds");
        auto scene=loadGlb(argv[1]);std::vector<DrawItem> all,leaf,solid;bool seenLeaf=false;
        for(const auto& item:scene.items){DrawItem d{item.mesh,item.object,item.material};all.push_back(d);const auto& m=scene.materials.material(item.material);
            if(m.alphaMode==AlphaMode::Mask){seenLeaf=true;leaf.push_back(d);
#if defined(PAINTER_REFERENCE_HIGH) || defined(PAINTER_REFERENCE_8X)
                const auto& s=scene.materials.texture(m.texture).sampler;
                if(s.minFilter!=9729||s.magFilter!=9729)throw std::runtime_error("high reference must use base-level linear sampler copy");
#endif
            }else{if(seenLeaf)throw std::runtime_error("opaque draws must precede MASK for depth tie classification");solid.push_back(d);}}
        if(leaf.empty()||solid.empty())throw std::runtime_error("tree must contain opaque and masked geometry");std::atomic_uint warnings{};
        {Window window(false);Device device;device.initialize(window,warnings);LightConfig light;
#if defined(PAINTER_REFERENCE_HIGH) || defined(PAINTER_REFERENCE_8X)
            const std::array<bool,1> policies{false};
#else
            const std::array<bool,2> policies{false,true};
#endif
            for(bool policy:policies){
#if defined(PAINTER_REFERENCE_HIGH) || defined(PAINTER_REFERENCE_8X)
                auto dir=std::filesystem::path(argv[2])/"reference";
#else
                auto dir=std::filesystem::path(argv[2])/(policy?"coverage":"ordinary");
#endif
                std::filesystem::create_directories(dir);Diagnostic depth(device);depth.init(false,false,&scene,referenceCamera(0,frames),true,true,light,0,glm::mat4(1),false,false,nullptr,policy);
                std::unique_ptr<Diagnostic> color;
                if(withColor){std::filesystem::create_directories(dir/"color");color=std::make_unique<Diagnostic>(device);color->init(false,false,&scene,referenceCamera(0,frames),false,true,light,0,glm::mat4(1),false,false,nullptr,policy);}
                for(int frame=0;frame<frames;++frame){auto uniform=makeFrameUniform(referenceCamera(frame,frames),light);uniform.lightViewProjection=depth.lightMatrix;depth.uniform.write(std::as_bytes(std::span(&uniform,1)));
                    auto a=depth.draw(all),b=depth.draw(leaf),c=depth.draw(solid);if(frame==0&&(a!=depth.draw(all)||b!=depth.draw(leaf)||c!=depth.draw(solid)))throw std::runtime_error("static pose changed");maskFile(dir/frameName(frame),a,b,c);
                    if(color){auto colorUniform=makeFrameUniform(referenceCamera(frame,frames),light);color->uniform.write(std::as_bytes(std::span(&colorUniform,1)));auto file=dir/"color"/frameName(frame);file.replace_extension(".ppm");colorFile(file,color->draw(all));}
                }
                std::cout<<dir<<" resolution "<<extent.width<<'x'<<extent.height<<" frames "<<frames<<'\n';
            }}
        if(warnings)throw std::runtime_error("Vulkan validation warnings/errors");
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}return 0;
}
