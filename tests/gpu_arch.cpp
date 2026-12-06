#define ARCH_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include <algorithm>
#include <bit>
#include <cstring>
#include <iomanip>
#include <fstream>
#include <limits>

namespace {
glm::mat4 cameraFor(const ImportedScene& scene) {
    glm::vec3 lo(std::numeric_limits<float>::max()), hi(std::numeric_limits<float>::lowest());
    for (const auto& item:scene.items) {
        const auto& mesh=scene.meshes.at(item.mesh);
        for(int c=0;c<8;++c) {
            glm::vec3 p(c&1 ? mesh.maximum.x : mesh.minimum.x,
                        c&2 ? mesh.maximum.y : mesh.minimum.y,
                        c&4 ? mesh.maximum.z : mesh.minimum.z);
            p=glm::vec3(item.object.model*glm::vec4(p,1));
            lo=glm::min(lo,p); hi=glm::max(hi,p);
        }
    }
    Camera camera;
    camera.fit(lo,hi);
    return Camera::projection(float(extent.width)/extent.height)*camera.view();
}
float decodeId(uint8_t value) {
    float v=float(value)/255.0f;
    return v <= .04045f ? v/12.92f : std::pow((v+.055f)/1.055f,2.4f);
}
float depthAt(const std::vector<uint8_t>& data,size_t index) {
    float v;
    std::memcpy(&v,data.data()+index*4,sizeof(v));
    return v;
}
void runArch(Device& device,const char* path,const std::filesystem::path& out,bool separated) {
    auto scene=loadGlb(path);
    auto vp=cameraFor(scene);
    std::vector<DrawItem> draw;
    for(auto& item:scene.items) draw.push_back({item.mesh,item.object,item.material});
    if (draw.size()!=19) throw std::runtime_error("Arch fixture has unexpected block count");
    auto reversed=draw;
    std::ranges::reverse(reversed);
    Diagnostic colour(device);
    colour.init(false,false,&scene,vp);
    auto a=colour.draw(draw),b=colour.draw(reversed);
    if (a!=colour.draw(draw) || b!=colour.draw(reversed))
        throw std::runtime_error("Arch readback not repeatable");
    std::vector<size_t> changed;
    for(size_t p=0;p<size_t(extent.width)*extent.height;++p)
        if(!std::equal(a.begin()+4*p,a.begin()+4*p+4,b.begin()+4*p)) changed.push_back(p);
    Diagnostic ids(device);
    ids.init(true,false,&scene,vp);
    auto idDraw=draw;
    for(size_t i=0;i<idDraw.size();++i) {
        idDraw[i].material=0;
        idDraw[i].object.tint=glm::vec4(decodeId(static_cast<uint8_t>(i+1)),0,0,1);
    }
    auto reverseIds=idDraw;
    std::ranges::reverse(reverseIds);
    auto idForward=ids.draw(idDraw), idReverse=ids.draw(reverseIds);
    Diagnostic depth(device);
    depth.init(true,false,&scene,vp,true);
    std::vector<std::vector<uint8_t>> isolated;
    for(auto& item:idDraw) isolated.push_back(depth.draw(std::span(&item,1)));
    std::ofstream csv(out);
    csv << "x,y,forward_id,reverse_id,forward_depth,reverse_depth,delta_ulp,reason\n";
    size_t ties=0,notTies=0,sameId=0;
    for(auto p:changed) {
        auto left=idForward[4*p], right=idReverse[4*p];
        if(left==right) { ++sameId; continue; }
        if(!left || !right || left>isolated.size() || right>isolated.size())
            throw std::runtime_error("ID coverage differs from colour render");
        float d0=depthAt(isolated[left-1],p),d1=depthAt(isolated[right-1],p);
        if(!std::isfinite(d0)||!std::isfinite(d1)||d0<.5f||d1<.5f)
            throw std::runtime_error("Isolated depth coverage invalid");
        auto bits0=std::bit_cast<uint32_t>(d0),bits1=std::bit_cast<uint32_t>(d1);
        for (const auto& block : isolated) {
            float candidate = depthAt(block,p);
            if (std::isfinite(candidate) && candidate > .5f && candidate < 1.0f
                && std::bit_cast<uint32_t>(candidate) + 2 < std::min(bits0,bits1))
                throw std::runtime_error("Winning IDs are not the nearest isolated surfaces");
        }
        auto delta=bits0>bits1 ? bits0-bits1 : bits1-bits0;
        bool tie=delta<=2;
        if(tie) ++ties; else ++notTies;
        csv << p%extent.width << ',' << p/extent.width << ',' << unsigned(left) << ',' << unsigned(right)
            << ',' << std::setprecision(9) << d0 << ',' << d1 << ',' << delta << ',' << (tie?"tie":"different") << '\n';
    }
    std::cout << path << " changed=" << changed.size() << " ties=" << ties
              << " non_ties=" << notTies << " same_id=" << sameId << '\n';
    if(sameId || notTies) throw std::runtime_error("Changed colour not explained by GPU ID/depth ties");
    if(separated && !changed.empty()) throw std::runtime_error("Staggered arch remains draw-order dependent");
}
}

int main(int argc,char** argv) {
    try {
        if(argc != 6) throw std::runtime_error("Expected UV, stone, staggered, separated, output directory");
        std::atomic_uint messages{};
        {
            Window window(false); Device device; device.initialize(window,messages);
            std::filesystem::create_directories(argv[5]);
            runArch(device,argv[1],std::filesystem::path(argv[5])/"uv-depth.csv",false);
            runArch(device,argv[2],std::filesystem::path(argv[5])/"stone-depth.csv",false);
            runArch(device,argv[3],std::filesystem::path(argv[5])/"stagger-depth.csv",false);
            runArch(device,argv[4],std::filesystem::path(argv[5])/"separated-depth.csv",true);
        }
        if(messages) throw std::runtime_error("Validation warnings or errors");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
