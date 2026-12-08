#include "render/Swapchain.hpp"

#include <algorithm>
#include <iostream>
#ifdef __ANDROID__
#include <android/log.h>
#include "platform/mobile/android_log.hpp"
#endif

namespace {
VkSurfaceFormatKHR chooseFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
    if (formats.empty()) throw std::runtime_error("Surface has no formats");
    if (formats.size() == 1 && formats.front().format == VK_FORMAT_UNDEFINED
        && formats.front().colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        return {VK_FORMAT_B8G8R8A8_SRGB, formats.front().colorSpace};
    for (auto preferred : {VK_FORMAT_B8G8R8A8_SRGB, VK_FORMAT_R8G8B8A8_SRGB}) {
        for (auto format : formats) {
            if (format.format == preferred && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
                return format;
        }
    }
    throw std::runtime_error("An sRGB nonlinear swapchain format is required");
}

VkCompositeAlphaFlagBitsKHR chooseAlpha(VkCompositeAlphaFlagsKHR supported) {
    for (auto mode : {VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
                      VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR}) {
        if (supported & mode) return mode;
    }
    throw std::runtime_error("Surface has no supported composite alpha mode");
}
}

bool Swapchain::initialize(VkExtent2D pixels, VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout, const std::filesystem::path& shaderDir, bool lighting, VkDescriptorSetLayout shadowLayout, bool painterly, bool hybrid, bool environment, bool hud, unsigned scale, bool forceComposite) {
    VkSurfaceCapabilitiesKHR caps;
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device_.physical, device_.surface, &caps), "query surface capabilities");
    transform_ = caps.currentTransform;
#ifdef __ANDROID__
    if (transform_ != VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR && transform_ != VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR && transform_ != VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR && transform_ != VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR) throw std::runtime_error("Unsupported Android surface transform");
#endif
    extent_ = caps.currentExtent;
    if (extent_.width == UINT32_MAX) {
        extent_.width = std::clamp(pixels.width, caps.minImageExtent.width, caps.maxImageExtent.width);
        extent_.height = std::clamp(pixels.height, caps.minImageExtent.height, caps.maxImageExtent.height);
    }
    if (!extent_.width || !extent_.height) return false;
    auto formats = enumerate<VkSurfaceFormatKHR>("enumerate surface formats", [&](auto* n, auto out) {
        return vkGetPhysicalDeviceSurfaceFormatsKHR(device_.physical, device_.surface, n, out);
    });
    auto format = chooseFormat(formats);
#ifdef __ANDROID__
    __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_SURFACE width=%u height=%u transform=%u format=%u colorspace=%u usages=%u",extent_.width,extent_.height,unsigned(transform_),unsigned(format.format),unsigned(format.colorSpace),unsigned(caps.supportedUsageFlags));
#endif
    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = device_.surface;
    info.minImageCount = caps.minImageCount + 1;
    if (caps.maxImageCount) info.minImageCount = std::min(info.minImageCount, caps.maxImageCount);
    info.imageFormat = format.format;
    info.imageColorSpace = format.colorSpace;
    info.imageExtent = extent_;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    const uint32_t families[]{device_.graphicsFamily, device_.presentFamily};
    if (families[0] != families[1]) {
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices = families;
    }
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = chooseAlpha(caps.supportedCompositeAlpha);
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;
    check(vkCreateSwapchainKHR(device_.logical, &info, nullptr, &chain_), "create swapchain");
    auto images = enumerate<VkImage>("enumerate swapchain images", [&](auto* n, auto out) {
        return vkGetSwapchainImagesKHR(device_.logical, chain_, n, out);
    });
    if (scale<50 || scale>100) throw std::invalid_argument("Render scale must be 50..100");
    [[maybe_unused]] const auto requestedScale = scale;
    bool composite=(scale<100 || forceComposite);
    if (composite && !painter::quality::canSample(device_.physical,format.format)) {
        std::cerr << "Requested scaled rendering unsupported for swapchain format; using 100% direct rendering\n";
#ifdef __ANDROID__
        __android_log_print(ANDROID_LOG_WARN,"PainterEngine","PAINTER_SCALE fallback=direct requested=%u effective=100",scale);
#endif
        composite=false;scale=100;
    }
    // A poll can append up to 32 records before the 300-sample window is flushed.
    if(device_.displayTiming)displayIntervals_.reserve(332);
    effectiveScale_=scale;
    auto e=painter::quality::scaled({extent_.width,extent_.height},scale);sceneExtent_={e.width,e.height};
    pipeline_.initialize(format.format, device_.depthFormat, cameraLayout, textureLayout, shaderDir,
                         composite ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                         false, false, false, lighting, shadowLayout, painterly, hybrid, environment, hud && !composite);
    if (composite) {
        VkAttachmentDescription colour{};colour.format=format.format;colour.samples=VK_SAMPLE_COUNT_1_BIT;
        colour.loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;colour.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
        colour.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;colour.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colour.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;colour.finalLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&ref;
        VkSubpassDependency dep{};dep.srcSubpass=VK_SUBPASS_EXTERNAL;dep.dstSubpass=0;dep.srcStageMask=dep.dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;dep.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=1;rp.pAttachments=&colour;rp.subpassCount=1;rp.pSubpasses=&sub;rp.dependencyCount=1;rp.pDependencies=&dep;
        check(vkCreateRenderPass(device_.logical,&rp,nullptr,&outputPass_),"create composite render pass");
        composite_=std::make_unique<painter::quality::Composite>(device_.logical);composite_->initialize(outputPass_,shaderDir);
        if (hud) { outputHud_=std::make_unique<painter::explore::HudPipeline>(device_.logical);outputHud_->initialize(outputPass_,shaderDir); }
        for(size_t i=0;i<scaledTargets_.size();++i){
            scaledTargets_[i]=painter::quality::Target::make(device_.physical,device_.logical,sceneExtent_,format.format,device_.depthFormat,pipeline_.renderPass());
            composite_->bindImage(static_cast<unsigned>(i),scaledTargets_[i]->colour.view);
        }
        auto bytes=scaledTargets_[0]->colour.bytes+scaledTargets_[0]->depth.bytes+scaledTargets_[1]->colour.bytes+scaledTargets_[1]->depth.bytes;
        std::cout << "Scaled scene: " << sceneExtent_.width << 'x' << sceneExtent_.height << ", requested image allocation bytes " << bytes << "\n";
#ifdef __ANDROID__
        __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_SCALE requested=%u effective=%u width=%u height=%u allocation_bytes=%llu path=composite",requestedScale,effectiveScale_,sceneExtent_.width,sceneExtent_.height,static_cast<unsigned long long>(bytes));
#endif
    }
#ifdef __ANDROID__
    else __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_SCALE requested=%u effective=%u width=%u height=%u allocation_bytes=0 path=direct",requestedScale,effectiveScale_,sceneExtent_.width,sceneExtent_.height);
#endif
    images_.resize(images.size());
    for (size_t i = 0; i < images.size(); ++i) {
        auto& target = images_[i];
        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = images[i];
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = format.format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        check(vkCreateImageView(device_.logical, &view, nullptr, &target.view), "create swapchain image view");
        if (!composite) target.depth.create(device_, extent_, device_.depthFormat);
        const VkImageView attachments[]{target.view, target.depth.view};
        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass = composite ? outputPass_ : pipeline_.renderPass();
        fb.attachmentCount = composite ? 1 : 2;
        fb.pAttachments = attachments;
        fb.width = extent_.width;
        fb.height = extent_.height;
        fb.layers = 1;
        check(vkCreateFramebuffer(device_.logical, &fb, nullptr, &target.framebuffer), "create framebuffer");
        VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        check(vkCreateSemaphore(device_.logical, &semaphore, nullptr, &target.finished), "create render-finished semaphore");
        if (device_.presentFences) {
            VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
            check(vkCreateFence(device_.logical, &fence, nullptr, &target.presentFence), "create present fence");
        }
    }
    std::cout << "Swapchain: " << extent_.width << 'x' << extent_.height << ", "
              << images.size() << " images, format " << format.format << ", depth " << device_.depthFormat << ", FIFO\n";
    return true;
}

void Swapchain::record(VkCommandBuffer cmd, uint32_t index, const SceneDraw& draw, size_t slot, VkQueryPool query, uint32_t queryBase) const {
    if (!composite_) {
        pipeline_.record(cmd, images_[index].framebuffer, extent_, draw);
        if(query){vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,query,queryBase+2);vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,query,queryBase+3);}
        return;
    }
    if (slot>=scaledTargets_.size()) throw std::out_of_range("scaled frame slot");
    const auto& target=*scaledTargets_[slot];
    SceneDraw scene{draw.meshes,draw.items,draw.camera,draw.textures,draw.shadow};
    pipeline_.record(cmd,target.framebuffer,sceneExtent_,scene);
    if(query)vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,query,queryBase+2);
    target.visibleToComposite(cmd);
    VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};pass.renderPass=outputPass_;pass.framebuffer=images_[index].framebuffer;pass.renderArea.extent=extent_;
    vkCmdBeginRenderPass(cmd,&pass,VK_SUBPASS_CONTENTS_INLINE);
    composite_->record(cmd,static_cast<unsigned>(slot),extent_);
    if(draw.hudCount){if(!outputHud_)throw std::logic_error("HUD unavailable in composite");outputHud_->record(cmd,draw.hudVertices,draw.hudCount);}
    vkCmdEndRenderPass(cmd);
    if(query)vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,query,queryBase+3);
}

VkResult Swapchain::present(uint32_t index) {
    auto& target = images_[index];
    VkPresentInfoKHR info{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &target.finished;
    info.swapchainCount = 1;
    info.pSwapchains = &chain_;
    info.pImageIndices = &index;
    VkSwapchainPresentFenceInfoEXT completion{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_EXT};
    if (target.presentFence) {
        if (target.pending) {
            check(vkWaitForFences(device_.logical, 1, &target.presentFence, VK_TRUE, UINT64_MAX), "wait for prior present");
            target.pending = false;
            check(vkResetFences(device_.logical, 1, &target.presentFence), "reset present fence");
        }
        completion.swapchainCount = 1;
        completion.pFences = &target.presentFence;
        info.pNext = &completion;
    }
    VkPresentTimeGOOGLE presentTime{++presentId_,0};
    VkPresentTimesInfoGOOGLE times{VK_STRUCTURE_TYPE_PRESENT_TIMES_INFO_GOOGLE};
    if(device_.displayTiming) {
        times.swapchainCount=1;times.pTimes=&presentTime;times.pNext=info.pNext;info.pNext=&times;
    }
    auto result = vkQueuePresentKHR(device_.present, &info);
    // WSI rejection still enqueues the presentation synchronization operations.
    target.pending = target.presentFence && (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR
        || result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_ERROR_SURFACE_LOST_KHR);
    if(device_.displayTiming && (presentId_%8)==0 && (result==VK_SUCCESS || result==VK_SUBOPTIMAL_KHR))collectDisplayTiming();
    return result;
}

void Swapchain::collectDisplayTiming() {
    if(!device_.getPastPresentationTiming)return;
    std::array<VkPastPresentationTimingGOOGLE,32> records{};uint32_t count=static_cast<uint32_t>(records.size());
    auto result=device_.getPastPresentationTiming(device_.logical,chain_,&count,records.data());
    if(result!=VK_SUCCESS && result!=VK_INCOMPLETE)return;
    std::sort(records.begin(),records.begin()+count,[](const auto& a,const auto& b){return a.presentID<b.presentID;});
    for(uint32_t i=0;i<count;++i){const auto& r=records[i];
        if(r.presentID<=displayCutoff_)continue;
        if(lastDisplayNs_ && r.actualPresentTime>lastDisplayNs_ && r.presentID==lastDisplayId_+1){
            double ms=double(r.actualPresentTime-lastDisplayNs_)/1e6;
            if(ms>0 && ms<1000){displayHz_=1000.0/ms;displayIntervals_.push_back(ms);}
        }
        lastDisplayNs_=r.actualPresentTime;lastDisplayId_=r.presentID;
    }
#ifdef __ANDROID__
    if(displayIntervals_.size()>=300){painter::mobile::logFrameSummary("display",painter::mobile::summarize(displayIntervals_,1000.0/30.0));displayIntervals_.clear();}
#endif
}
void Swapchain::waitForPresents() {
    for (auto& target : images_) {
        if (target.pending) {
            check(vkWaitForFences(device_.logical, 1, &target.presentFence, VK_TRUE, UINT64_MAX), "drain present fence");
            target.pending = false;
        }
    }
}

Swapchain::~Swapchain() {
    for (auto& target : images_) {
        vkDestroyFence(device_.logical, target.presentFence, nullptr);
        vkDestroySemaphore(device_.logical, target.finished, nullptr);
        vkDestroyFramebuffer(device_.logical, target.framebuffer, nullptr);
        target.depth.destroy(device_.logical);
        vkDestroyImageView(device_.logical, target.view, nullptr);
    }
    for(auto& target:scaledTargets_) target.reset();
    outputHud_.reset();composite_.reset();
    vkDestroyRenderPass(device_.logical,outputPass_,nullptr);
    vkDestroySwapchainKHR(device_.logical, chain_, nullptr);
}
