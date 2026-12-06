#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>

int main(int,char**) {
    try {
        std::atomic_uint messages{};
        {
            Window window(false);
            Device device;
            device.initialize(window,messages);
            LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
            {
                Diagnostic test(device);
                test.init(false,false,nullptr,glm::mat4(1),false,true,light);
                DrawItem white{0,{glm::mat4(1),glm::vec4(1)},0};
                auto pixels=test.draw(std::span(&white,1));
                expect(pixels,8,8,{218,203,188,255},3);
                white.material=2; // encoded 128 grey is decoded to linear first
                pixels=test.draw(std::span(&white,1));
                expect(pixels,8,8,{109,102,93,255},3);
            }
            for (auto direction : {glm::vec3(1,0,0), glm::vec3(0,0,-1)}) {
                light.direction=direction;
                Diagnostic test(device);
                test.init(false,false,nullptr,glm::mat4(1),false,true,light);
                DrawItem white{0,{glm::mat4(1),glm::vec4(1)},0};
                expect(test.draw(std::span(&white,1)),8,8,{89,124,149,255},3);
            }
            {
                Diagnostic test(device);
                LightConfig ambientOnly{{0,0,1},{.1f,.2f,.3f},{0,0,0}};
                test.init(false,false,nullptr,glm::mat4(1),false,true,ambientOnly);
                DrawItem white{0,{glm::mat4(1),glm::vec4(1)},0};
                expect(test.draw(std::span(&white,1)),8,8,{89,124,149,255},3);
            }
            {
                Diagnostic test(device);
                LightConfig neutral{{0,0,1},{.2f,.2f,.2f},{.3f,.3f,.3f}};
                test.init(false,false,nullptr,glm::mat4(1),false,true,neutral);
                DrawItem white{0,{glm::mat4(1),glm::vec4(1)},0};
                expect(test.draw(std::span(&white,1)),8,8,{188,188,188,255},3);
            }
            {
                auto model=glm::rotate(glm::mat4(1),glm::radians(60.0f),glm::vec3(0,1,0));
                model=glm::scale(model,glm::vec3(2,.5f,3));
                light.direction={0,0,1};
                Diagnostic test(device);
                test.init(false,false,nullptr,glm::inverse(model),false,true,light);
                DrawItem white{0,{model,glm::vec4(1)},0};
                // N dot L = cos 60 = .5; ambient + .5 direct = (.4,.4,.4).
                expect(test.draw(std::span(&white,1)),8,8,{170,170,170,255},3);
            }
            {
                Diagnostic test(device);
                light.direction={0,0,1};
                test.init(false,false,nullptr,glm::mat4(1),false,true,light);
                DrawItem cancelled{10,{glm::mat4(1),glm::vec4(1)},0};
                expect(test.draw(std::span(&cancelled,1)),8,8,{89,124,149,255},3);
            }
            {
                Diagnostic test(device);
                test.init();
                DrawItem cancelled{10,{glm::mat4(1),glm::vec4(1)},0};
                expect(test.draw(std::span(&cancelled,1)),8,8,{200,200,200,255},3);
            }
        }
        if (messages) throw std::runtime_error("Vulkan validation message");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
