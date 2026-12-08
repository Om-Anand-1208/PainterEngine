#include "platform/Window.hpp"
#include "scene/Glb.hpp"
#include "scene/Lighting.hpp"
#include "scene/DrawValidation.hpp"
#include "render/Depth.hpp"
#include "render/Pipeline.hpp"
#include "render/ShadowPass.hpp"
#include <SDL3/SDL_main.h>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iostream>

namespace {
#if defined(GROWTH_REFERENCE_8X)
constexpr VkExtent2D extent{2560,1440};
#elif defined(GROWTH_REFERENCE_DIAGNOSTIC)
constexpr VkExtent2D extent{1280,720};
#elif defined(GROWTH_DIAGNOSTIC)
constexpr VkExtent2D extent{320,180};
#elif defined(ARCH_DIAGNOSTIC)
constexpr VkExtent2D extent{960,600};
#else
constexpr VkExtent2D extent{16,16};
#endif
struct Diagnostic {
    const Device& device;
    Pipeline pipeline;
    std::unique_ptr<ShadowPass> shadows;
    glm::mat4 lightMatrix{1};
    size_t shadowFrame{};
    size_t lastShadowFrame{};
    Textures textures;
    MeshBuffers meshes;
    Buffer uniform, readback;
    VkCommandPool pool{};
    VkDescriptorSetLayout cameraLayout{};
    VkDescriptorPool descriptors{};
    VkDescriptorSet camera{};
    VkImage image{};
    VkDeviceMemory imageMemory{};
    VkImageView view{};
    VkFramebuffer framebuffer{};
    DepthAttachment depth;
    std::vector<MaterialId> filterMaterials;
    MaterialId importedMaterial{};
    MaterialId maskMaterial{}, maskHalf{}, maskWhite{}, maskOpaque{}, maskDouble{}, opaqueDouble{}, whiteDouble{}, maskMip{};
    MaterialId linearClamp{}, linearMirror{};
    uint32_t asymmetricImage{};
    uint32_t asymmetricColumn{};
    MaterialId asymmetricMaterial{};
    std::array<size_t,3> initialTextureCounts{};

    explicit Diagnostic(const Device& d) : device(d), pipeline(d.logical), textures(d) {}
    ~Diagnostic() {
        vkDeviceWaitIdle(device.logical);
        vkDestroyFramebuffer(device.logical,framebuffer,nullptr);
        depth.destroy(device.logical);
        vkDestroyImageView(device.logical,view,nullptr);
        vkDestroyImage(device.logical,image,nullptr);
        vkFreeMemory(device.logical,imageMemory,nullptr);
        vkDestroyDescriptorPool(device.logical,descriptors,nullptr);
        vkDestroyDescriptorSetLayout(device.logical,cameraLayout,nullptr);
        vkDestroyCommandPool(device.logical,pool,nullptr);
    }

    void init(bool unlit = false, bool explicitLod = false, const ImportedScene* arch = nullptr,
              glm::mat4 cameraMatrix = glm::mat4(1), bool depthOutput = false, bool lighting = false, LightConfig light = {}, uint32_t shadowSize = 0, glm::mat4 lightProjection = glm::mat4(1), bool painterly = false, bool hybrid = false, const ImportedScene* maskScene = nullptr, bool coverageMips = false, bool environment = false, bool softShadow = false, bool animeTone = false) {
        lightMatrix = lightProjection;
        if (shadowSize) { shadows=std::make_unique<ShadowPass>(device); shadows->initialize(shadowSize,std::filesystem::path(SDL_GetBasePath())/"shaders"); }
        VkFormatProperties fp;
        vkGetPhysicalDeviceFormatProperties(device.physical,
            depthOutput ? VK_FORMAT_R32_SFLOAT : VK_FORMAT_R8G8B8A8_SRGB,&fp);
        if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT))
            throw std::runtime_error("Offscreen sRGB attachment unsupported");
        VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        ci.queueFamilyIndex=device.graphicsFamily;
        check(vkCreateCommandPool(device.logical,&ci,nullptr,&pool),"create diagnostic pool");
        Materials materials;
        ImageData chart{2,2,{255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255}};
        auto imageId=materials.addImage(std::move(chart));
        SamplerData nearest;
        nearest.magFilter=nearest.minFilter=9728;
        auto texture=materials.addTexture({imageId,nearest});
        materials.addMaterial({texture,{1,1,1,1}});
        auto greyImage=materials.addImage({1,1,{128,128,128,255}});
        auto greyTexture=materials.addTexture({greyImage,nearest});
        materials.addMaterial({greyTexture,{1,1,1,1}});
        auto clamp=nearest; clamp.wrapS=clamp.wrapT=33071;
        materials.addMaterial({materials.addTexture({imageId,clamp}),{1,1,1,1}});
        auto mirror=nearest; mirror.wrapS=mirror.wrapT=33648;
        materials.addMaterial({materials.addTexture({imageId,mirror}),{1,1,1,1}});
        auto linear=nearest; linear.magFilter=linear.minFilter=9729;
        materials.addMaterial({materials.addTexture({imageId,linear}),{1,1,1,1}});
        auto mip=linear; mip.minFilter=9987;
        materials.addMaterial({materials.addTexture({imageId,mip}),{1,1,1,1}});
        ImageData odd{7,3,std::vector<uint8_t>(7*3*4,255)};
        auto oddId=materials.addImage(std::move(odd));
        materials.addMaterial({materials.addTexture({oddId,mip}),{1,1,1,1}});
        ImageData stripe{2,2,{0,0,0,255,255,255,255,255,0,0,0,255,255,255,255,255}};
        auto stripeId=materials.addImage(std::move(stripe));
        materials.addMaterial({materials.addTexture({stripeId,mip}),{1,1,1,1}});
        ImageData column{1,7,std::vector<uint8_t>(1*7*4,255)};
        auto columnId=materials.addImage(std::move(column));
        materials.addMaterial({materials.addTexture({columnId,mip}),{1,1,1,1}});
        ImageData asymmetric{7,3,std::vector<uint8_t>(7*3*4,255)};
        for (int y=0; y<3; ++y) for (int x=0; x<7; ++x) {
            auto index=(y*7+x)*4;
            for (int c=0; c<3; ++c) asymmetric.rgba[index+c] = (x % 2) ? 255 : 0;
        }
        asymmetricImage=materials.addImage(std::move(asymmetric));
        asymmetricMaterial=materials.addMaterial({materials.addTexture({asymmetricImage,mip}),{1,1,1,1}});
        ImageData columnData{1,7,std::vector<uint8_t>(7*4,255)};
        for (int y=0; y<7; ++y) for (int c=0; c<3; ++c)
            columnData.rgba[y*4+c] = (y%2) ? 255 : 0;
        asymmetricColumn=materials.addImage(std::move(columnData));
        for (int magFilter : {9728,9729}) for (int minFilter : {9728,9729,9984,9985,9986,9987}) {
            auto mode=nearest; mode.minFilter=minFilter; mode.magFilter=magFilter;
            filterMaterials.push_back(materials.addMaterial({materials.addTexture({imageId,mode}),{1,1,1,1}}));
        }
        auto linearClampMode=linear; linearClampMode.wrapS=linearClampMode.wrapT=33071;
        linearClamp=materials.addMaterial({materials.addTexture({imageId,linearClampMode}),{1,1,1,1}});
        auto linearMirrorMode=linear; linearMirrorMode.wrapS=linearMirrorMode.wrapT=33648;
        linearMirror=materials.addMaterial({materials.addTexture({imageId,linearMirrorMode}),{1,1,1,1}});
        auto imported = loadGlb(PAINTER_UV_FIXTURE);
        const auto& sourceMaterial = imported.materials.material(imported.items.at(0).material);
        const auto& sourceTexture = imported.materials.texture(sourceMaterial.texture);
        auto importedImage = materials.addImage(imported.materials.image(sourceTexture.image));
        auto importedTexture = materials.addTexture({importedImage, sourceTexture.sampler});
        importedMaterial = materials.addMaterial({importedTexture, sourceMaterial.factor});
        if (maskScene) {
            const auto& m=maskScene->materials.material(maskScene->items.at(0).material);
            const auto& t=maskScene->materials.texture(m.texture);
            auto image=materials.addImage(maskScene->materials.image(t.image));
            SamplerData n; n.magFilter=n.minFilter=9728; n.wrapS=n.wrapT=33071;
            auto tex=materials.addTexture({image,n});
            maskMaterial=materials.addMaterial({tex,{1,1,1,1},AlphaMode::Mask,.5f});
            maskHalf=materials.addMaterial({tex,{1,1,1,.5f},AlphaMode::Mask,.5f});
            maskWhite=materials.addMaterial({0,{1,1,1,1},AlphaMode::Mask,.5f});
            maskOpaque=materials.addMaterial({tex,{1,1,1,1},AlphaMode::Opaque,.5f});
            maskDouble=materials.addMaterial({tex,{1,1,1,1},AlphaMode::Mask,.5f,true});
            opaqueDouble=materials.addMaterial({tex,{1,1,1,1},AlphaMode::Opaque,.5f,true});
            whiteDouble=materials.addMaterial({0,{1,1,1,1},AlphaMode::Opaque,.5f,true});
            SamplerData ms; ms.magFilter=9729;ms.minFilter=9987;ms.wrapS=ms.wrapT=33071;
            maskMip=materials.addMaterial({materials.addTexture({image,ms}),{1,1,1,1},AlphaMode::Mask,.5f});
        }
        if (arch) materials = arch->materials;
        textures.initialize(materials,pool,coverageMips);
        initialTextureCounts = textures.diagnosticCounts();
        if (!arch && (textures.mipLevels(oddId) != 3 || textures.mipLevels(columnId) != 3
            || textures.mipLevels(0) != 1))
            throw std::runtime_error("Unexpected mip chain level count");

        MeshData quad;
        quad.vertices={
            {{-1,-1,.5},{0,0,1},{1,1,1},{0,0}},
            {{ 1,-1,.5},{0,0,1},{1,1,1},{1,0}},
            {{ 1, 1,.5},{0,0,1},{1,1,1},{1,1}},
            {{-1, 1,.5},{0,0,1},{1,1,1},{0,1}}};
        quad.indices={0,2,1,0,3,2};
        MeshRegistry registry;
        registry.add(quad,"readback quad",true);
        for (auto uv : {glm::vec2(-.25f,.25f),glm::vec2(.25f,-.25f),glm::vec2(.5f,.25f),glm::vec2(.25f,.25f)}) {
            auto constant = quad;
            for (auto& vertex : constant.vertices) vertex.uv = uv;
            registry.add(std::move(constant),"constant UV",true);
        }
        auto coloured=quad;
        for (auto& vertex : coloured.vertices) vertex.colour={.5f,.25f,1};
        registry.add(std::move(coloured),"vertex colour",true);
        auto minified=quad;
        for (auto& vertex : minified.vertices) vertex.uv *= 128.0f;
        registry.add(std::move(minified),"implicit minification",true);
        for (auto uv : {glm::vec2(.125f,.125f), glm::vec2(.84f,.875f)}) {
            auto marker = quad;
            for (auto& vertex : marker.vertices) vertex.uv = uv;
            registry.add(std::move(marker), "orientation marker", true);
        }
        auto magnified=quad;
        for (auto& vertex : magnified.vertices) vertex.uv={.375f,.25f};
        registry.add(std::move(magnified),"magnification",true);
        auto cancellation = quad;
        cancellation.vertices[0].normal = cancellation.vertices[3].normal = {0,0,17};
        cancellation.vertices[1].normal = cancellation.vertices[2].normal = {0,0,-15};
        registry.add(std::move(cancellation),"normal cancellation",true);
        auto largeCoordinates=quad;
        for(auto& vertex:largeCoordinates.vertices) vertex.position+=glm::vec3(1e6f,-1e6f,0);
        registry.add(std::move(largeCoordinates),"bounded art coordinates",true);
        if (arch) registry = arch->meshes;
        meshes.upload(device,pool,registry);

        VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount=1; li.pBindings=&binding;
        check(vkCreateDescriptorSetLayout(device.logical,&li,nullptr,&cameraLayout),"create camera layout");
        VkDescriptorPoolSize count{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets=1; pi.poolSizeCount=1; pi.pPoolSizes=&count;
        check(vkCreateDescriptorPool(device.logical,&pi,nullptr,&descriptors),"create camera pool");
        uniform.create(device,sizeof(FrameUniform),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        FrameUniform identity = makeFrameUniform(cameraMatrix, light);
        identity.lightViewProjection = lightMatrix;
        uniform.write(std::as_bytes(std::span(&identity,1)));
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool=descriptors; ai.descriptorSetCount=1; ai.pSetLayouts=&cameraLayout;
        check(vkAllocateDescriptorSets(device.logical,&ai,&camera),"allocate camera set");
        VkDescriptorBufferInfo bi{uniform.handle(),0,sizeof(identity)};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet=camera; write.descriptorCount=1; write.descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; write.pBufferInfo=&bi;
        vkUpdateDescriptorSets(device.logical,1,&write,0,nullptr);

        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType=VK_IMAGE_TYPE_2D; ii.format=depthOutput ? VK_FORMAT_R32_SFLOAT : VK_FORMAT_R8G8B8A8_SRGB;
        ii.extent={extent.width,extent.height,1}; ii.mipLevels=ii.arrayLayers=1;
        ii.samples=VK_SAMPLE_COUNT_1_BIT; ii.tiling=VK_IMAGE_TILING_OPTIMAL;
        ii.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        ii.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateImage(device.logical,&ii,nullptr,&image),"create diagnostic image");
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device.logical,image,&req);
        VkMemoryAllocateInfo mi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        mi.allocationSize=req.size; mi.memoryTypeIndex=memoryType(device,req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        check(vkAllocateMemory(device.logical,&mi,nullptr,&imageMemory),"allocate diagnostic image");
        check(vkBindImageMemory(device.logical,image,imageMemory,0),"bind diagnostic image");
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image=image; vi.viewType=VK_IMAGE_VIEW_TYPE_2D; vi.format=ii.format;
        vi.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        check(vkCreateImageView(device.logical,&vi,nullptr,&view),"create diagnostic view");
        depth.create(device,extent,device.depthFormat);
        pipeline.initialize(ii.format,device.depthFormat,cameraLayout,textures.layout(),
            std::filesystem::path(SDL_GetBasePath())/"shaders",VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,unlit,explicitLod,depthOutput,lighting,shadows ? shadows->descriptorLayout() : VK_NULL_HANDLE,painterly,hybrid,environment,false,softShadow,animeTone);
        VkImageView attachments[]{view,depth.view};
        VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fi.renderPass=pipeline.renderPass(); fi.attachmentCount=2; fi.pAttachments=attachments;
        fi.width=extent.width; fi.height=extent.height; fi.layers=1;
        check(vkCreateFramebuffer(device.logical,&fi,nullptr,&framebuffer),"create diagnostic framebuffer");
        readback.create(device,extent.width*extent.height*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    }

    std::vector<uint8_t> readMip(uint32_t id, uint32_t level, uint32_t width, uint32_t height) {
        Buffer target;
        target.create(device, size_t(width)*height*4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool=pool; ai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount=1;
        VkCommandBuffer cmd{};
        check(vkAllocateCommandBuffers(device.logical,&ai,&cmd),"allocate mip read");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd,&begin),"begin mip read");
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.image=textures.diagnosticImage(id);
        barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        barrier.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,level,1,0,1};
        barrier.oldLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.srcAccessMask=VK_ACCESS_SHADER_READ_BIT;
        barrier.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,
            0,0,nullptr,0,nullptr,1,&barrier);
        VkBufferImageCopy copy{};
        copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,level,0,1};
        copy.imageExtent={width,height,1};
        vkCmdCopyImageToBuffer(cmd,barrier.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,target.handle(),1,&copy);
        barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
        barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            0,0,nullptr,0,nullptr,1,&barrier);
        VkBufferMemoryBarrier host{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT; host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
        host.srcQueueFamilyIndex=host.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        host.buffer=target.handle(); host.size=VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,
            0,0,nullptr,1,&host,0,nullptr);
        check(vkEndCommandBuffer(cmd),"end mip read");
        VkFenceCreateInfo f{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence fence{};
        check(vkCreateFence(device.logical,&f,nullptr,&fence),"create mip fence");
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO}; submit.commandBufferCount=1; submit.pCommandBuffers=&cmd;
        auto result=vkQueueSubmit(device.graphics,1,&submit,fence);
        if (result == VK_SUCCESS) result=vkWaitForFences(device.logical,1,&fence,VK_TRUE,UINT64_MAX);
        vkDestroyFence(device.logical,fence,nullptr);
        check(result,"submit mip read");
        std::vector<uint8_t> bytes(size_t(width)*height*4);
        target.read(std::as_writable_bytes(std::span(bytes)));
        vkFreeCommandBuffers(device.logical,pool,1,&cmd);
        return bytes;
    }

    std::array<float,2> shadowDepth(uint32_t size, int x0=-1, int y0=-1, int x1=-1, int y1=-1) {
        if (!shadows || !shadows->diagnosticReadbackSupported()) throw std::runtime_error("Shadow depth transfer unsupported");
        Buffer target; target.create(device,8,VK_BUFFER_USAGE_TRANSFER_DST_BIT,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ai.commandPool=pool; ai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount=1;
        VkCommandBuffer cmd{}; check(vkAllocateCommandBuffers(device.logical,&ai,&cmd),"allocate shadow depth readback");
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; bi.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd,&bi),"begin shadow depth readback");
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}; barrier.image=shadows->diagnosticImage(lastShadowFrame);
        barrier.subresourceRange={VK_IMAGE_ASPECT_DEPTH_BIT,0,1,0,1}; barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        barrier.oldLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL; barrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.srcAccessMask=VK_ACCESS_SHADER_READ_BIT; barrier.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        VkBufferImageCopy copies[2]{};
        for(int i=0;i<2;++i) { copies[i].bufferOffset=i*4; copies[i].imageSubresource={VK_IMAGE_ASPECT_DEPTH_BIT,0,0,1}; copies[i].imageOffset={int32_t(i ? (x1<0 ? int(size/8) : x1) : (x0<0 ? int(size/2) : x0)),int32_t(i ? (y1<0 ? int(size/8) : y1) : (y0<0 ? int(size/2) : y0)),0}; copies[i].imageExtent={1,1,1}; }
        vkCmdCopyImageToBuffer(cmd,barrier.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,target.handle(),2,copies);
        barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; barrier.newLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT; barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
        VkBufferMemoryBarrier host{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER}; host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT; host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
        host.srcQueueFamilyIndex=host.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED; host.buffer=target.handle(); host.size=VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_HOST_BIT,0,0,nullptr,1,&host,1,&barrier);
        check(vkEndCommandBuffer(cmd),"end shadow depth readback");
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence fence{}; check(vkCreateFence(device.logical,&fi,nullptr,&fence),"create shadow readback fence");
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO}; submit.commandBufferCount=1; submit.pCommandBuffers=&cmd;
        auto result=vkQueueSubmit(device.graphics,1,&submit,fence); if(result==VK_SUCCESS) result=vkWaitForFences(device.logical,1,&fence,VK_TRUE,UINT64_MAX);
        vkDestroyFence(device.logical,fence,nullptr); check(result,"submit shadow depth readback");
        std::array<std::byte,8> data{}; target.read(data); vkFreeCommandBuffers(device.logical,pool,1,&cmd);
        std::array<float,2> out{};
        for(int i=0;i<2;++i) { if(shadows->diagnosticFormat()==VK_FORMAT_D32_SFLOAT) std::memcpy(&out[i],data.data()+4*i,4); else { uint16_t v; std::memcpy(&v,data.data()+4*i,2); out[i]=float(v)/65535.0f; } }
        return out;
    }

    std::vector<uint8_t> draw(std::span<const DrawItem> items) {
        validateDrawItems(items);
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool=pool; ai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount=1;
        VkCommandBuffer cmd{};
        check(vkAllocateCommandBuffers(device.logical,&ai,&cmd),"allocate diagnostic command");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd,&begin),"begin diagnostic command");
        if (shadows) { lastShadowFrame=shadowFrame; shadows->record(cmd,shadowFrame,lightMatrix,meshes,items,textures); }
        pipeline.record(cmd,framebuffer,extent,{meshes,items,camera,textures,shadows ? shadows->descriptor(shadowFrame) : VK_NULL_HANDLE});
        if (shadows) shadowFrame = (shadowFrame+1)%2;
        VkImageMemoryBarrier imageBarrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        imageBarrier.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        imageBarrier.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
        imageBarrier.oldLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        imageBarrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        imageBarrier.srcQueueFamilyIndex=imageBarrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        imageBarrier.image=image;
        imageBarrier.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,
            0,0,nullptr,0,nullptr,1,&imageBarrier);
        VkBufferImageCopy copy{};
        copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        copy.imageExtent={extent.width,extent.height,1};
        vkCmdCopyImageToBuffer(cmd,image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,readback.handle(),1,&copy);
        VkBufferMemoryBarrier host{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT; host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
        host.srcQueueFamilyIndex=host.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        host.buffer=readback.handle(); host.size=VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,0,nullptr,1,&host,0,nullptr);
        check(vkEndCommandBuffer(cmd),"end diagnostic command");
        VkFenceCreateInfo f{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence fence{};
        check(vkCreateFence(device.logical,&f,nullptr,&fence),"create diagnostic fence");
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO}; submit.commandBufferCount=1; submit.pCommandBuffers=&cmd;
        auto result=vkQueueSubmit(device.graphics,1,&submit,fence);
        if (result == VK_SUCCESS) result=vkWaitForFences(device.logical,1,&fence,VK_TRUE,UINT64_MAX);
        vkDestroyFence(device.logical,fence,nullptr);
        check(result,"submit/read diagnostic");
        std::vector<uint8_t> pixels(size_t(extent.width)*extent.height*4);
        readback.read(std::as_writable_bytes(std::span(pixels)));
        vkFreeCommandBuffers(device.logical,pool,1,&cmd);
        if (textures.diagnosticCounts() != initialTextureCounts)
            throw std::runtime_error("Texture upload or descriptor count changed during draw");
        return pixels;
    }
};

void expect(const std::vector<uint8_t>& pixels, int x, int y, std::array<int,4> expected, int tolerance) {
    auto offset=(y*16+x)*4;
    std::cout << "pixel (" << x << "," << y << ") actual";
    for(int i=0;i<4;++i) std::cout << " " << int(pixels[offset+i]);
    std::cout << " expected";
    for(int v:expected) std::cout << " " << v;
    std::cout << " tolerance " << tolerance << '\n';
    for(int i=0;i<4;++i)
        if (std::abs(int(pixels[offset+i])-expected[i])>tolerance) throw std::runtime_error("GPU pixel mismatch");
}
}

#if !defined(ARCH_DIAGNOSTIC) && !defined(LIGHT_DIAGNOSTIC)
int main(int, char**) {
    try {
        std::atomic_uint messages{};
        {
            Window window(false);
            Device device;
            device.initialize(window,messages);
            {
            Diagnostic test(device);
            test.init();
            DrawItem chart{0,{glm::mat4(1),glm::vec4(1)},1};
            auto pixels=test.draw(std::span(&chart,1));
            // White orientation response is linear .58 + .40 * dot(+Z, light).
            const float response=.58f+.4f*.45f/std::sqrt(.5f*.5f+.85f*.85f+.45f*.45f);
            const float encoded=1.055f*std::pow(response,1.0f/2.4f)-.055f;
            const int bright=std::lround(encoded*255);
            expect(pixels,4,4,{bright,0,0,255},2);
            expect(pixels,12,4,{0,bright,0,255},2);
            expect(pixels,4,12,{0,0,bright,255},2);
            expect(pixels,12,12,{bright,bright,bright,255},2);

            DrawItem near{0,{glm::mat4(1),glm::vec4(1,0,0,1)},0};
            DrawItem far{0,{glm::mat4(1),glm::vec4(0,1,0,1)},0};
            near.object.model[3][2]=-.2f;
            far.object.model[3][2]=.2f;
            std::array<DrawItem,2> a{near,far},b{far,near};
            auto forward=test.draw(a);
            auto reverse=test.draw(b);
            expect(forward,8,8,{bright,0,0,255},2);
            if (forward!=reverse || test.draw(a)!=forward || test.draw(b)!=reverse)
                throw std::runtime_error("Distinct-depth draw orders differ or are not repeatable");
            far.object.model[3][2]=-.2f;
            a={near,far}; b={far,near};
            auto coplanarA=test.draw(a),coplanarB=test.draw(b);
            expect(coplanarA,8,8,{bright,0,0,255},2);
            expect(coplanarB,8,8,{0,bright,0,255},2);
            if (test.draw(a)!=coplanarA || test.draw(b)!=coplanarB)
                throw std::runtime_error("Coplanar control is not repeatable");
            size_t changed=0;
            for (size_t i=0; i<coplanarA.size(); i+=4)
                if (!std::equal(coplanarA.begin()+i,coplanarA.begin()+i+4,coplanarB.begin()+i)) ++changed;
            if (changed!=extent.width*extent.height) throw std::runtime_error("Unexpected coplanar diff coverage");
            std::cout << "Coplanar tie pixels changed: " << changed << "\n";
            std::cout << "Distinct-depth order independent; equal-depth control is order dependent\n";
            }
            {
            Diagnostic test(device);
            test.init(true);
            DrawItem imported{0,{glm::mat4(1),glm::vec4(1)},test.importedMaterial};
            auto importedPixels=test.draw(std::span(&imported,1));
            expect(importedPixels,4,4,{240,50,40,255},2);
            expect(importedPixels,12,4,{45,205,80,255},2);
            expect(importedPixels,4,12,{35,95,235,255},2);
            expect(importedPixels,12,12,{245,210,55,255},2);
            imported.mesh=7;
            importedPixels=test.draw(std::span(&imported,1));
            expect(importedPixels,8,8,{255,255,255,255},2);
            imported.mesh=8;
            importedPixels=test.draw(std::span(&imported,1));
            expect(importedPixels,8,8,{20,20,20,255},2);
            DrawItem white{0,{glm::mat4(1),glm::vec4(.5f,.5f,.5f,1)},0};
            auto whitePixels=test.draw(std::span(&white,1));
            expect(whitePixels,8,8,{188,188,188,255},2);
            DrawItem multiplied{5,{glm::mat4(1),glm::vec4(.5f,1,.5f,1)},0};
            auto multipliedPixels=test.draw(std::span(&multiplied,1));
            expect(multipliedPixels,8,8,{137,137,188,255},2);
            DrawItem grey{0,{glm::mat4(1),glm::vec4(.5f,.5f,.5f,1)},2};
            auto greyPixels=test.draw(std::span(&grey,1));
            expect(greyPixels,8,8,{92,92,92,255},2);
            DrawItem sample{1,{glm::mat4(1),glm::vec4(1)},1};
            auto pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{0,255,0,255},2);
            sample.material=3; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.material=4; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.mesh=2; sample.material=1; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{0,0,255,255},2);
            sample.material=3; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.material=4; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.mesh=1; sample.material=5; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{0,255,0,255},2);
            sample.material=test.linearClamp; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.material=test.linearMirror; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.mesh=2; sample.material=5; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{0,0,255,255},2);
            sample.material=test.linearClamp; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.material=test.linearMirror; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{255,0,0,255},2);
            sample.mesh=3; sample.material=5; pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{188,188,0,255},2);
            sample.mesh=9;
            for (size_t i=0;i<test.filterMaterials.size();++i) {
                sample.material=test.filterMaterials[i];
                pixels=test.draw(std::span(&sample,1));
                if(i<6) expect(pixels,8,8,{255,0,0,255},2);
                else expect(pixels,8,8,{225,137,0,255},3);
            }
            sample.mesh=6;
            for(size_t i=0;i<test.filterMaterials.size();++i) {
                sample.material=test.filterMaterials[i];
                pixels=test.draw(std::span(&sample,1));
                if(i%6==0) expect(pixels,8,8,{255,0,0,255},2);
                else expect(pixels,8,8,{188,188,188,255},3);
            }
            }
            {
            Diagnostic test(device);
            test.init(true,true);
            DrawItem sample{0,{glm::mat4(1),glm::vec4(1,1,1,1)},8};
            auto pixels=test.draw(std::span(&sample,1));
            expect(pixels,8,8,{188,188,188,255},2);
            for (size_t i=0; i<test.filterMaterials.size(); ++i) {
                sample.mesh=4; sample.material=test.filterMaterials[i]; sample.object.tint.w=1.0f;
                pixels=test.draw(std::span(&sample,1));
                if (i % 6 < 2) expect(pixels,8,8,{255,0,0,255},2);
                else expect(pixels,8,8,{188,188,188,255},2);
                sample.object.tint.w=.25f;
                pixels=test.draw(std::span(&sample,1));
                if (i % 6 < 4) expect(pixels,8,8,{255,0,0,255},2);
                else expect(pixels,8,8,{240,99,99,255},3);
            }
            auto mip0=test.readMip(test.asymmetricImage,0,7,3);
            for (size_t y=0; y<3; ++y) for(size_t x=0; x<7; ++x) for(size_t c=0; c<4; ++c) {
                uint8_t expected = c==3 || x%2 ? 255 : 0;
                if (mip0[(y*7+x)*4+c] != expected) throw std::runtime_error("Asymmetric level zero mismatch");
            }
            auto mip1=test.readMip(test.asymmetricImage,1,3,1);
            auto mip2=test.readMip(test.asymmetricImage,2,1,1);
            std::cout << "7x3 mip 1 red: " << int(mip1[0]) << " " << int(mip1[4]) << " " << int(mip1[8])
                      << " mip 2 red: " << int(mip2[0]) << "\n";
            if (std::abs(int(mip1[0])-213)>3 || std::abs(int(mip1[4])-255)>2
                || std::abs(int(mip1[8])-213)>3 || std::abs(int(mip2[0])-255)>2)
                throw std::runtime_error("Asymmetric mip bytes differ from linear-blit oracle");
            for (size_t x=0; x<3; ++x) for(size_t c=0; c<4; ++c) {
                int expected = c==3 || x==1 ? 255 : 213;
                if (std::abs(int(mip1[x*4+c])-expected)>3) throw std::runtime_error("Mip channel mismatch");
            }
            for (int c=0; c<4; ++c) if (std::abs(int(mip2[c])-255)>2)
                throw std::runtime_error("Final mip channel mismatch");
            auto column0=test.readMip(test.asymmetricColumn,0,1,7);
            for(size_t y=0; y<7; ++y) for(size_t c=0; c<4; ++c) {
                uint8_t expected=c==3 || y%2 ? 255 : 0;
                if(column0[y*4+c] != expected) throw std::runtime_error("Column level zero mismatch");
            }
            auto columnMip1=test.readMip(test.asymmetricColumn,1,1,3);
            auto columnMip2=test.readMip(test.asymmetricColumn,2,1,1);
            std::cout << "1x7 mip 1 red: " << int(columnMip1[0]) << " " << int(columnMip1[4]) << " " << int(columnMip1[8])
                      << " mip 2 red: " << int(columnMip2[0]) << "\n";
            if (std::abs(int(columnMip1[0])-213)>3 || std::abs(int(columnMip1[4])-255)>2
                || std::abs(int(columnMip1[8])-213)>3 || std::abs(int(columnMip2[0])-255)>2)
                throw std::runtime_error("Asymmetric column mip bytes differ from oracle");
            for (size_t y=0; y<3; ++y) for(size_t c=0; c<4; ++c) {
                int expected = c==3 || y==1 ? 255 : 213;
                if (std::abs(int(columnMip1[y*4+c])-expected)>3)
                    throw std::runtime_error("Column mip channel mismatch");
            }
            for (int c=0; c<4; ++c) if (std::abs(int(columnMip2[c])-255)>2)
                throw std::runtime_error("Column final mip channel mismatch");
            sample.mesh=4; sample.material=test.asymmetricMaterial;
            for (float lod : {0.0f,1.0f,2.0f}) {
                sample.object.tint.w=lod;
                pixels=test.draw(std::span(&sample,1));
                if (lod<2) expect(pixels,8,8,{225,225,225,255},3);
                else expect(pixels,8,8,{255,255,255,255},2);
            }
            sample.mesh=0;
            for (MaterialId whiteMip : {MaterialId(7), MaterialId(9)}) {
                sample.material=whiteMip;
                for (float lod : {0.0f,1.0f,2.0f}) {
                    sample.object.tint.w=lod;
                    pixels=test.draw(std::span(&sample,1));
                    expect(pixels,8,8,{255,255,255,255},2);
                }
            }
            }
        }
        if(messages) throw std::runtime_error("Vulkan validation warnings or errors");
        return 0;
    } catch(const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

#endif
