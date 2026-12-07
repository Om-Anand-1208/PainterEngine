#include "platform/Window.hpp"
#include "render/Textures.hpp"
#include "render/Pipeline.hpp"
#include <filesystem>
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
            {
                Textures recovered(device); recovered.initialize(materials,pool);
                VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};
                VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};ci.bindingCount=1;ci.pBindings=&binding;VkDescriptorSetLayout camera{};
                check(vkCreateDescriptorSetLayout(device.logical,&ci,nullptr,&camera),"create pipeline failure layout");
                try {
                    for(int point=1;point<=2;++point) { bool rejected=false; try { Pipeline failed(device.logical);failed.setDiagnosticFailpoint(point);failed.initialize(VK_FORMAT_R8G8B8A8_SRGB,device.depthFormat,camera,recovered.layout(),std::filesystem::path(SDL_GetBasePath())/"shaders"); } catch(const std::runtime_error& e) { rejected=std::string(e.what()).find("Injected double-sided")!=std::string::npos; } if(!rejected)throw std::runtime_error("Pipeline failure not reached"); }
                    { bool rejected=false; try { Pipeline failed(device.logical);failed.setDiagnosticFailpoint(3);failed.initialize(VK_FORMAT_R8G8B8A8_SRGB,device.depthFormat,camera,recovered.layout(),std::filesystem::path(SDL_GetBasePath())/"shaders",VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,false,false,false,true,VK_NULL_HANDLE,false,false,true); } catch(const std::runtime_error& e) { rejected=std::string(e.what()).find("Injected sky")!=std::string::npos; } if(!rejected) throw std::runtime_error("Sky failure not reached"); }
                    { bool rejected=false; try { Pipeline failed(device.logical);failed.initialize(VK_FORMAT_R8G8B8A8_SRGB,device.depthFormat,camera,recovered.layout(),"/nonexistent-painter-shaders",VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,false,false,false,true,VK_NULL_HANDLE,false,false,true); } catch(const std::runtime_error&) { rejected=true; } if(!rejected) throw std::runtime_error("Missing sky shader accepted"); }
                    { Pipeline valid(device.logical);valid.initialize(VK_FORMAT_R8G8B8A8_SRGB,device.depthFormat,camera,recovered.layout(),std::filesystem::path(SDL_GetBasePath())/"shaders"); }
                } catch(...) {vkDestroyDescriptorSetLayout(device.logical,camera,nullptr);throw;}
                vkDestroyDescriptorSetLayout(device.logical,camera,nullptr);
                std::cout << "2 double-sided and 2 sky pipeline failures cleaned up; recovery passed\n";
            }
            vkDestroyCommandPool(device.logical,pool,nullptr);
            std::cout << "12 ownership failures cleaned up; subsequent initialization passed\n";
        }
        if(messages) throw std::runtime_error("Validation warning or error during failpoint test");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
