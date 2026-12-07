#include "platform/Window.hpp"
#include "render/ShadowPass.hpp"
#include <SDL3/SDL_main.h>
#include <iostream>
int main(int,char**) {
    try {
        std::atomic_uint warnings{};
        {
            Window window(false); Device device; device.initialize(window,warnings);
            auto dir=std::filesystem::path(SDL_GetBasePath())/"shaders";
            for(int point=1;point<=25;++point) {
                bool rejected=false;
                try { ShadowPass pass(device); setShadowFailpoint(point); pass.initialize(512,dir); }
                catch(const std::runtime_error& e) { if(std::string(e.what()).find("Injected shadow") == std::string::npos) throw; rejected=true; }
                if(!rejected) throw std::runtime_error("Shadow failpoint not reached");
            }
            { ShadowPass valid(device); valid.initialize(512,dir); }
            std::cout << "25 shadow ownership failpoints cleaned up; recovery succeeded\n";
        }
        if(warnings) throw std::runtime_error("Vulkan validation warning during shadow failure tests");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
