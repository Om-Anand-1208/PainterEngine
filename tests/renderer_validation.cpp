#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include "render/ShadowMaps.hpp"
#include <SDL3/SDL_main.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
int main(int,char**) {
    try {
        std::atomic_uint validation{};
        {
            Window window(false);
            Device device; device.initialize(window,validation);
            for (uint32_t size : {512u,1024u,2048u})
                std::cout << "sampled depth support " << size << ": VkFormat " << selectShadowFormat(device.physical,size) << '\n';
            if (selectShadowFormat(device.physical,1) != VK_FORMAT_UNDEFINED)
                throw std::runtime_error("Unsupported shadow size accepted");
            if (selectShadowFormat(device.physical,1024)!=VK_FORMAT_UNDEFINED) {
                ShadowMaps maps(device); maps.initialize(1024);
                if (!maps.image(0) || !maps.image(1) || maps.image(0)==maps.image(1) || !maps.view(0) || !maps.view(1) || !maps.sampler()) throw std::runtime_error("Invalid shadow storage");
                std::cout << "two frame-local shadow allocations, bytes " << maps.allocationBytes() << "\n";
            }
            auto badMesh=makeMesh(Shape::Cube);
            badMesh.vertices[0].normal={0,0,0};
            bool badNormal=false;
            try { MeshRegistry rejected; rejected.add(badMesh,"invalid cube"); }
            catch(const std::invalid_argument& e) { badNormal=std::string(e.what()).find("normal")!=std::string::npos; }
            if(!badNormal) throw std::runtime_error("Invalid mesh accepted by renderer admission");
            MeshRegistry meshes; meshes.add(makeMesh(Shape::Cube),"cube");
            Materials materials;
            Materials maskedMaterials;
            auto image=maskedMaterials.addImage({1,1,{255,255,255,128}});
            auto texture=maskedMaterials.addTexture({image,{}});
            maskedMaterials.addMaterial({texture,{1,1,1,1},AlphaMode::Mask,.5f});
            for (int mode=0;mode<4;++mode) {
                bool rejectedMask=false;
                try { Renderer unsupported(device,std::filesystem::path(SDL_GetBasePath())/"shaders");
                      unsupported.initialize(meshes,maskedMaterials,mode!=0,{},mode==1 ? 512 : 0,false,mode>=2,mode==3); }
                catch(const std::invalid_argument&) { rejectedMask=true; }
                if(!rejectedMask) throw std::runtime_error("Unsupported MASK mode accepted");
            }
            Renderer renderer(device,std::filesystem::path(SDL_GetBasePath())/"shaders");
            renderer.initialize(meshes,materials,true);
            Camera camera;
            DrawItem item{0,{glm::scale(glm::mat4(1),glm::vec3(2,0,3)),glm::vec4(1)},0};
            bool rejected=false;
            try { renderer.draw(window.drawableSize(),false,camera,std::span(&item,1)); }
            catch(const std::invalid_argument& e) { rejected=std::string(e.what()).find("draw 0 mesh 0")!=std::string::npos; }
            if(!rejected) throw std::runtime_error("Renderer accepted singular transform");
            item.object.model=glm::mat4(1);
            item.art.scales.x=-1; rejected=false;
            try { renderer.draw(window.drawableSize(),false,camera,std::span(&item,1)); }
            catch(const std::invalid_argument&) { rejected=true; }
            if(!rejected) throw std::runtime_error("Invalid artistic data accepted");
            item.art=ArtProfile{};
            bool presented=false;
            for(int i=0;i<30 && !presented;++i) presented=renderer.draw(window.drawableSize(),false,camera,std::span(&item,1));
            if(!presented) throw std::runtime_error("Renderer failed to recover");
            renderer.waitIdle();
            std::cout << "singular draw rejected before acquire; valid frame presented after rejection\n";
        }
        if(validation) throw std::runtime_error("Vulkan validation message");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
