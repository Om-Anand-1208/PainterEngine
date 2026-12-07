#define LIGHT_DIAGNOSTIC
#define GROWTH_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include "scene/ShadowProjection.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iomanip>
#include <sstream>

int main(int argc,char** argv) {
    try {
        if(argc!=4) throw std::runtime_error("usage: m8a_motion_gpu asset output frames");
        const int frames=std::stoi(argv[3]); if(frames<2 || frames>120) throw std::runtime_error("frames must be in [2,120]");
        auto scene=loadGlb(argv[1]); std::vector<DrawItem> items;
        for(const auto& x:scene.items) items.push_back({x.mesh,x.object,x.material});
        std::filesystem::create_directories(argv[2]); std::atomic_uint warnings{};
        {
            Window window(false); Device device; device.initialize(window,warnings);
            LightConfig light; auto lightMatrix=shadowProjection(scene.meshes,items,light.direction);
            Diagnostic target(device); target.init(false,false,&scene,glm::mat4(1),false,true,light,512,lightMatrix,false,false,nullptr,false,true);
            m8a::Config config; config.enabled=true;
            std::vector<uint8_t> previous;
            for(int i=0;i<frames;++i) {
                float t=float(i)/float(frames-1); glm::vec3 eye{0,1.7f,4.5f-12.f*t};
                Camera camera; camera.setView(eye,eye+glm::vec3(0,0,-1));
                auto vp=Camera::projection(float(extent.width)/extent.height)*camera.view();
                auto inverse=glm::inverse(vp); std::array<float,16> values{}; std::copy_n(glm::value_ptr(inverse),16,values.begin());
                auto uniform=makeFrameUniform(vp,light); uniform.lightViewProjection=lightMatrix;
                uniform.environment=m8a::makeTail(config,{eye.x,eye.y,eye.z},values);
                target.uniform.write(std::as_bytes(std::span(&uniform,1)));
                auto pixels=target.draw(items);
                if(!previous.empty() && previous==pixels) throw std::runtime_error("camera movement produced identical frames");
                previous=pixels; std::ostringstream name; name<<std::setw(3)<<std::setfill('0')<<i<<".ppm";
                std::ofstream image(std::filesystem::path(argv[2])/name.str(),std::ios::binary);
                image<<"P6\n"<<extent.width<<' '<<extent.height<<"\n255\n";
                for(size_t j=0;j<pixels.size();j+=4) image.write(reinterpret_cast<const char*>(pixels.data()+j),3);
                if(!image) throw std::runtime_error("motion frame write failed");
            }
            std::cout<<"PASS: "<<frames<<" actual Vulkan camera positions from plaza through arch; ordinary mips and 512 full-fit shadows\n";
        }
        if(warnings) throw std::runtime_error("Vulkan validation warning");
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
