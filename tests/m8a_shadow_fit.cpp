#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/ShadowProjection.hpp"
#include <glm/gtc/matrix_transform.hpp>

int main() {
    try {
        std::atomic_uint messages{};
        {
            Window window(false); Device device; device.initialize(window,messages);
            MeshData quad;
            quad.vertices={{{-1,-1,.5},{0,0,1},{1,1,1},{0,0}},{{1,-1,.5},{0,0,1},{1,1,1},{1,0}},{{1,1,.5},{0,0,1},{1,1,1},{1,1}},{{-1,1,.5},{0,0,1},{1,1,1},{0,1}}};
            quad.indices={0,2,1,0,3,2}; MeshRegistry meshes; meshes.add(quad,"quad",true);
            DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
            auto blocker=receiver; blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
            auto terrain=receiver; terrain.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(4,0,-.1f)),glm::vec3(3,3,1));
            std::array<DrawItem,2> local{receiver,blocker}; std::array<DrawItem,3> all{receiver,blocker,terrain};
            LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
            auto fixture=loadGlb(PAINTER_UV_FIXTURE);
            for(uint32_t size : {512u,1024u}) for(bool localFit : {false,true}) {
                auto fit=localFit ? std::span<const DrawItem>(local) : std::span<const DrawItem>(all);
                auto matrix=shadowProjection(meshes,fit,light.direction);
                Diagnostic test(device); test.init(false,false,nullptr,glm::mat4(1),false,true,light,size,matrix,false,false,&fixture);
                for (auto& item : all) item.material=test.whiteDouble;
                auto pixels=test.draw(all);
                auto at=[&](glm::vec3 p) { auto v=matrix*glm::vec4(p,1); return glm::vec3(v)/v.w; };
                auto b=at({0,0,.7f}), r=at({.7f,.7f,.5f});
                auto px=[&](float x) { return int((x*.5f+.5f)*size); };
                auto depth=test.shadowDepth(size,px(b.x),px(b.y),px(r.x),px(r.y));
                std::cout << "sampled " << depth[0] << "/" << b.z << " " << depth[1] << "/" << r.z << std::endl;
                expect(pixels,8,8,{89,124,149,255},3);
                expect(pixels,2,2,{218,203,188,255},3);
                if(std::abs(depth[0]-b.z)>3e-5f || std::abs(depth[1]-r.z)>3e-5f) throw std::runtime_error("fitted shadow depth mismatch");
                if(localFit) {
                    auto outside=at({4,0,.4f});
                    if(std::abs(outside.x)<=1 && std::abs(outside.y)<=1) throw std::runtime_error("terrain control should be outside local fit");
                    Diagnostic distant(device);
                    distant.init(false,false,nullptr,glm::translate(glm::mat4(1),glm::vec3(-4,0,0)),false,true,light,size,matrix,false,false,&fixture);
                    for(auto& item : all) item.material=distant.whiteDouble;
                    expect(distant.draw(all),8,8,{218,203,188,255},3);
                    std::cout << "out-of-frustum terrain receiver lit PASS\n";
                }
                std::cout << (localFit ? "local" : "full") << ' ' << size << " depth blocker " << depth[0] << " receiver " << depth[1] << " PASS\n";
            }
        }
        if(messages) throw std::runtime_error("Vulkan validation message");
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
