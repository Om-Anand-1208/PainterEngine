#include "platform/Window.hpp"
#include "render/Textures.hpp"
#include <SDL3/SDL_main.h>
#include <iostream>

int main(int,char**) {
    try {
        std::atomic_uint messages{};
        {
            Window window(false);
            Device device;
            device.initialize(window,messages);
            Materials materials;
            for (int point=1; point<=4; ++point) {
                bool injected=false;
                try {
                    Buffer::setDiagnosticFailpoint(point);
                    Buffer staging;
                    staging.create(device, 16, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
                } catch (const std::exception& e) {
                    if (std::string(e.what()).find("Injected buffer failure") == std::string::npos) throw;
                    injected=true;
                }
                if (!injected) throw std::runtime_error("Missing staging buffer failpoint");
            }
            { Buffer staging; staging.create(device, 16, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT); }
            std::cout << "4 partial staging buffer failures cleaned up; recovery passed\n";
            int failures=0;
            for (int point=1; point<=13; ++point) {
                VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
                info.queueFamilyIndex=device.graphicsFamily;
                VkCommandPool pool{};
                check(vkCreateCommandPool(device.logical,&info,nullptr,&pool),"failure test pool");
                try {
                    {
                        Textures texture(device);
                        texture.setDiagnosticFailpoint(point);
                        texture.initialize(materials,pool);
                    }
                } catch(const std::exception& e) {
                    if (std::string(e.what()).find("Injected") == std::string::npos) throw;
                    ++failures;
                }
                vkDestroyCommandPool(device.logical,pool,nullptr);
            }
            if(failures != 12) throw std::runtime_error("Unexpected failpoint count");
            VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
            info.queueFamilyIndex=device.graphicsFamily;
            VkCommandPool pool{};
            check(vkCreateCommandPool(device.logical,&info,nullptr,&pool),"recovery pool");
            { Textures recovered(device); recovered.initialize(materials,pool); }
            vkDestroyCommandPool(device.logical,pool,nullptr);
            std::cout << "12 ownership failures cleaned up; subsequent initialization passed\n";
        }
        if(messages) throw std::runtime_error("Validation warning or error during failpoint test");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
