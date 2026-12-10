#include "render/Renderer.hpp"
#include "scene/DrawValidation.hpp"
#include "scene/ShadowProjection.hpp"

#include <iostream>
#include <algorithm>
#include <vector>
#include <chrono>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#ifdef __ANDROID__
#include "platform/mobile/android_log.hpp"
#endif

void Renderer::initialize(const MeshRegistry& registry, const Materials& materials, bool lighting, LightConfig light, uint32_t shadowSize, bool benchmark, bool painterly, bool hybrid, bool coverageMips, m8a::Config environment, std::span<const DrawItem> shadowFitItems, bool hud, unsigned scale, bool forceComposite, bool softShadow, bool animeTone) {
    if (hybrid && !painterly) throw std::invalid_argument("Hybrid mode requires artistic pipeline");
    environment_ = m8a::validated(environment);
    if (environment_.panoramaMaterial != UINT32_MAX && !environment_.enabled) throw std::invalid_argument("Painted sky requires daylight environment");
    if (environment_.enabled && !lighting) throw std::invalid_argument("Environment requires lit or shadow lighting");
    if (!shadowFitItems.empty() && !shadowSize) throw std::invalid_argument("Local shadow fit requires shadows");
    shadowFitItems_.assign(shadowFitItems.begin(),shadowFitItems.end());
    if(scale<50||scale>100)throw std::invalid_argument("Render scale must be 50..100");
    scale_=scale;forceComposite_=forceComposite;shadowSize_=shadowSize;softShadow_=softShadow;animeTone_=animeTone;
    hud_ = hud;
    painterly_ = painterly;
    hybrid_ = hybrid;
    light_ = validatedLight(light);
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device_.physical, &properties);
        if (properties.limits.maxPushConstantsSize < sizeof(ObjectData) + sizeof(ArtProfile) + sizeof(glm::vec4))
            throw std::runtime_error("Material coverage requires 128 bytes of push constants");
        if (properties.limits.maxUniformBufferRange < sizeof(FrameUniform)) throw std::runtime_error("Frame uniform exceeds device limit");
    }
    registry_ = &registry;
    if (benchmark) {
        uint32_t count=0; vkGetPhysicalDeviceQueueFamilyProperties(device_.physical,&count,nullptr);
        std::vector<VkQueueFamilyProperties> properties(count);
        vkGetPhysicalDeviceQueueFamilyProperties(device_.physical,&count,properties.data());
        timestampBits_=properties.at(device_.graphicsFamily).timestampValidBits;
        VkPhysicalDeviceProperties gpu{}; vkGetPhysicalDeviceProperties(device_.physical,&gpu);
        timestampPeriod_=gpu.limits.timestampPeriod;
        if (timestampBits_) {
            VkQueryPoolCreateInfo query{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; query.queryType=VK_QUERY_TYPE_TIMESTAMP; query.queryCount=8;
            check(vkCreateQueryPool(device_.logical,&query,nullptr,&queryPool_),"create timestamp query pool");
            timings_.reserve(4096);
            for(auto& samples:passTimings_)samples.reserve(300);
#ifdef __ANDROID__
            for(auto& samples:hostTimings_)samples.reserve(300);
#endif
        } else std::cout << "GPU timestamps unsupported by selected queue\n";
    }
    if (shadowSize) {
        shadow_ = std::make_unique<ShadowPass>(device_);
        shadow_->initialize(shadowSize, shaderDir_);
    }
    lighting_ = lighting;
    VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool.queueFamilyIndex = device_.graphicsFamily;
    check(vkCreateCommandPool(device_.logical, &pool, nullptr, &pool_), "create graphics command pool");
    meshes_.upload(device_, pool_, registry);
    textures_.initialize(materials, pool_, coverageMips);
    VkDescriptorSetLayoutBinding binding{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layout.bindingCount = 1;
    layout.pBindings = &binding;
    check(vkCreateDescriptorSetLayout(device_.logical, &layout, nullptr, &cameraLayout_), "create camera set layout");
    VkDescriptorPoolSize count{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, static_cast<uint32_t>(frames_.size())};
    VkDescriptorPoolCreateInfo descriptors{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    descriptors.maxSets = count.descriptorCount;
    descriptors.poolSizeCount = 1;
    descriptors.pPoolSizes = &count;
    check(vkCreateDescriptorPool(device_.logical, &descriptors, nullptr, &descriptorPool_), "create descriptor pool");

    for (auto& frame : frames_) {
        if (hud_) frame.hudBuffer.create(device_, 8192 * sizeof(painter::explore::HudVertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        frame.cameraBuffer.create(device_, sizeof(FrameUniform), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        VkDescriptorSetAllocateInfo sets{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        sets.descriptorPool = descriptorPool_;
        sets.descriptorSetCount = 1;
        sets.pSetLayouts = &cameraLayout_;
        check(vkAllocateDescriptorSets(device_.logical, &sets, &frame.cameraSet), "allocate camera set");
        VkDescriptorBufferInfo buffer{frame.cameraBuffer.handle(), 0, sizeof(FrameUniform)};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = frame.cameraSet;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        write.pBufferInfo = &buffer;
        vkUpdateDescriptorSets(device_.logical, 1, &write, 0, nullptr);
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool = pool_;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc.commandBufferCount = 1;
        check(vkAllocateCommandBuffers(device_.logical, &alloc, &frame.cmd), "allocate frame command buffer");
        VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        check(vkCreateSemaphore(device_.logical, &semaphore, nullptr, &frame.acquired), "create acquire semaphore");
        VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        check(vkCreateFence(device_.logical, &fence, nullptr, &frame.submitted), "create submission fence");
    }
}

bool Renderer::draw(VkExtent2D pixels, bool resized, const Camera& camera, std::span<const DrawItem> items, std::span<const painter::explore::HudVertex> hud) {
    validateDrawItems(items);
    for (const auto& item : items) {
        const auto& material = textures_.material(item.material);
        (void)material;
    }
    glm::mat4 lightViewProjection(1);
    if (shadow_) lightViewProjection=shadowProjection(*registry_, shadowFitItems_.empty() ? items : std::span<const DrawItem>(shadowFitItems_), light_.direction);
    if (!swapchain_ || resized || recreate_) {
        // A failed replacement must leave the next frame in the recreation path.
        recreate_ = true;
        if (swapchain_) {
            waitIdle();
            swapchain_.reset();
        }
        auto replacement = std::make_unique<Swapchain>(device_);
        if (!replacement->initialize(pixels, cameraLayout_, textures_.layout(), shaderDir_, lighting_, shadow_ ? shadow_->descriptorLayout() : VK_NULL_HANDLE, painterly_, hybrid_, environment_.enabled, hud_, scale_, forceComposite_,softShadow_ && shadow_!=nullptr,animeTone_,environment_.panoramaMaterial != UINT32_MAX)) {
            recreate_ = true;
            return false;
        }
        swapchain_ = std::move(replacement);
        recreate_ = false;
    }

    const auto extent = swapchain_->extent();
    float aspect=static_cast<float>(extent.width) / extent.height;
#ifdef __ANDROID__
    auto transform=swapchain_->transform();
    float angle=transform==VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR ? 90.f : transform==VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR ? 180.f : transform==VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR ? 270.f : 0.f;
    auto preRotation=glm::rotate(glm::mat4(1),glm::radians(angle),glm::vec3(0,0,1));
    auto uniform = makeFrameUniform(preRotation * camera.projectionForView(aspect) * camera.view(), light_);
#else
    auto uniform = makeFrameUniform(camera.projectionForView(aspect) * camera.view(), light_);
#endif
    uniform.lightViewProjection = lightViewProjection;
    uniform.effects = effects_;
    uniform.lakeSplash = lakeSplash_;
    uniform.lakeWind = lakeWind_;
    uniform.lakeRipples = lakeRipples_;
    if (environment_.enabled) {
        const auto inverse = glm::inverse(uniform.viewProjection);
        std::array<float,16> matrix{};
        std::copy_n(glm::value_ptr(inverse), matrix.size(), matrix.begin());
        const auto eye = camera.position();
        uniform.environment = m8a::makeTail(environment_, {eye.x, eye.y, eye.z}, matrix);
    }
    auto& frame = frames_[nextFrame_];
#ifdef __ANDROID__
    using HostClock=std::chrono::steady_clock;
    auto hostStart=HostClock::now();
#endif
    check(vkWaitForFences(device_.logical, 1, &frame.submitted, VK_TRUE, UINT64_MAX), "wait for frame slot");
#ifdef __ANDROID__
    auto fenceDone=HostClock::now();
#endif
    collectTiming(nextFrame_);
#ifdef PAINTER_TESTS
    if(captureRequested_) {
        if(!swapchain_->supportsReadback())throw std::runtime_error("Swapchain readback unavailable");
        const size_t bytes=size_t(extent.width)*extent.height*4;
        if(!frame.capture || frame.captureBytes!=bytes){
            frame.capture=std::make_unique<Buffer>();
            frame.capture->create(device_,bytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
            frame.captureBytes=bytes;
        }
    }
#endif
    if (!hud.empty()) {
        if (!hud_ || hud.size()>8192) throw std::runtime_error("Invalid HUD vertices");
        frame.hudBuffer.write(std::as_bytes(hud));
    }
    uint32_t image{};
    // A finite timeout lets SDL process close/minimize events when presentation stalls.
#ifdef __ANDROID__
    auto acquireStart=HostClock::now();
#endif
    auto acquired = vkAcquireNextImageKHR(device_.logical, swapchain_->handle(), 50'000'000,
        frame.acquired, VK_NULL_HANDLE, &image);
#ifdef __ANDROID__
    auto acquireDone=HostClock::now();
#endif
    if (acquired == VK_TIMEOUT || acquired == VK_NOT_READY) return false;
    if (acquired == VK_ERROR_OUT_OF_DATE_KHR) {
        recreate_ = true;
        return false;
    }
    if (acquired != VK_SUBOPTIMAL_KHR) check(acquired, "acquire swapchain image");

#ifdef __ANDROID__
    auto recordStart=HostClock::now();
#endif
    check(vkResetCommandBuffer(frame.cmd, 0), "reset command buffer");
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(frame.cmd, &begin), "begin command buffer");
    const uint32_t queryBase=uint32_t(nextFrame_*4);
    if (queryPool_) { vkCmdResetQueryPool(frame.cmd,queryPool_,queryBase,4); vkCmdWriteTimestamp(frame.cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,queryPool_,queryBase); }
    frame.cameraBuffer.write(std::as_bytes(std::span(&uniform, 1)));
    if (shadow_) shadow_->record(frame.cmd, nextFrame_, lightViewProjection, meshes_, items, textures_);
    if(queryPool_)vkCmdWriteTimestamp(frame.cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,queryPool_,queryBase+1);
    swapchain_->record(frame.cmd, image, {meshes_, items, frame.cameraSet, textures_, shadow_ ? shadow_->descriptor(nextFrame_) : VK_NULL_HANDLE, hud.empty() ? VK_NULL_HANDLE : frame.hudBuffer.handle(), static_cast<uint32_t>(hud.size()), environment_.panoramaMaterial == UINT32_MAX ? VK_NULL_HANDLE : textures_.set(environment_.panoramaMaterial)}, nextFrame_, queryPool_,queryBase);
#ifdef PAINTER_TESTS
    if(captureRequested_)swapchain_->copyForReadback(frame.cmd,image,frame.capture->handle());
#endif
    check(vkEndCommandBuffer(frame.cmd), "end command buffer");
#ifdef __ANDROID__
    auto recordDone=HostClock::now();
#endif

    auto finished = swapchain_->renderFinished(image);
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
        | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
#ifdef __ANDROID__
    // In timestamp mode, wait for acquisition before the first timestamp.
    // Otherwise the elapsed span can include presentation-image wait time.
    if (queryPool_) waitStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
#endif
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &frame.acquired;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &frame.cmd;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &finished;
    // Every early return above leaves the slot fence signaled.
    check(vkResetFences(device_.logical, 1, &frame.submitted), "reset submission fence");
#ifdef __ANDROID__
    auto submitStart=HostClock::now();
#endif
    check(vkQueueSubmit(device_.graphics, 1, &submit, frame.submitted), "submit scene");
#ifdef PAINTER_TESTS
    if(captureRequested_){capturedSlot_=nextFrame_;captureRequested_=false;}
#endif
#ifdef __ANDROID__
    auto submitDone=HostClock::now();
#endif
    if (queryPool_) frame.timestampPending=true;
#ifdef __ANDROID__
    auto presentStart=HostClock::now();
#endif
    auto presented = swapchain_->present(image);
#ifdef __ANDROID__
    auto presentDone=HostClock::now();
    if(queryPool_ && timingCount_>=30) {
        auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
        const double values[]{ms(hostStart,fenceDone),ms(acquireStart,acquireDone),ms(recordStart,recordDone),ms(submitStart,submitDone),ms(presentStart,presentDone)};
        const char* names[]{"cpu_fence","cpu_acquire","cpu_record","cpu_submit","cpu_present"};
        for(size_t i=0;i<hostTimings_.size();++i){auto& samples=hostTimings_[i];samples.push_back(values[i]);if(samples.size()>=300){painter::mobile::logFrameSummary(names[i],painter::mobile::summarize(samples,fpsCap_?1000.0/fpsCap_:1000.0/30));samples.clear();}}
    }
#endif
    if (presented != VK_SUBOPTIMAL_KHR && presented != VK_ERROR_OUT_OF_DATE_KHR)
        check(presented, "present image");
    recreate_ = acquired == VK_SUBOPTIMAL_KHR || presented != VK_SUCCESS;
    nextFrame_ = (nextFrame_ + 1) % frames_.size();
    return presented != VK_ERROR_OUT_OF_DATE_KHR;
}

#ifdef PAINTER_TESTS
std::vector<uint8_t> Renderer::readDiagnosticCapture() {
    if(capturedSlot_>=frames_.size())throw std::logic_error("No diagnostic capture");
    auto& frame=frames_[capturedSlot_];
    check(vkWaitForFences(device_.logical,1,&frame.submitted,VK_TRUE,UINT64_MAX),"wait for capture");
    std::vector<uint8_t> bytes(frame.captureBytes);
    frame.capture->read(std::as_writable_bytes(std::span(bytes)));
    capturedSlot_=static_cast<size_t>(-1);
    return bytes;
}
#endif

void Renderer::collectTiming(size_t slot) {
    auto& frame=frames_[slot];
    if (!queryPool_ || !frame.timestampPending) return;
    uint64_t values[8]{};
    const auto status=vkGetQueryPoolResults(device_.logical,queryPool_,uint32_t(slot*4),4,sizeof(values),values,2*sizeof(uint64_t),VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if(status!=VK_SUCCESS && status!=VK_NOT_READY)check(status,"read GPU timestamps");
    if(status==VK_NOT_READY || !values[1] || !values[3] || !values[5] || !values[7]) { frame.timestampPending=false;return; }
    uint64_t mask=timestampBits_>=64 ? UINT64_MAX : ((uint64_t(1)<<timestampBits_)-1);
    auto duration=[&](size_t a,size_t b){return double((values[b*2]-values[a*2])&mask)*timestampPeriod_/1e6;};
    lastGpuMs_=duration(0,3);
    if (timingCount_++ >= 30 && timings_.size()<timings_.capacity()) {
        timings_.push_back(lastGpuMs_);
        for(size_t i=0;i<3;++i)passTimings_[i].push_back(duration(i,i+1));
    }
#ifdef __ANDROID__
    if (timings_.size() >= 300) {
        double budget=fpsCap_?1000.0/fpsCap_:1000.0/30;
        painter::mobile::logFrameSummary("gpu",painter::mobile::summarize(timings_,budget));
        const char* names[]{"gpu_shadow","gpu_scene","gpu_composite"};
        for(size_t i=0;i<3;++i){painter::mobile::logFrameSummary(names[i],painter::mobile::summarize(passTimings_[i],budget));passTimings_[i].clear();}
        timings_.clear();
    }
#endif
    frame.timestampPending=false;
}
void Renderer::reportTimings() {
    if (!queryPool_) return;
    for(size_t i=0;i<frames_.size();++i) collectTiming(i);
#ifdef __ANDROID__
    if (!timings_.empty()) painter::mobile::logFrameSummary("gpu",painter::mobile::summarize(timings_,1000.0/30.0));
#endif
    if (timings_.empty()) { std::cout << "GPU timing: insufficient samples after 30-frame warmup\n"; return; }
    std::sort(timings_.begin(),timings_.end());
    std::cout << "GPU timing: warmup 30, samples " << timings_.size() << ", median ms " << timings_[timings_.size()/2]
              << ", p95 ms " << timings_[(timings_.size()-1)*95/100] << ", valid bits " << timestampBits_ << ", period ns " << timestampPeriod_ << '\n';
}
void Renderer::applyRenderQuality(unsigned percent,uint32_t size) {
    const auto started=std::chrono::steady_clock::now();
    if(percent<50||percent>100)throw std::invalid_argument("Render scale must be 50..100");
    if(size!=0 && size!=512 && size!=1024 && size!=2048)throw std::invalid_argument("Invalid shadow size");
    if(size && selectShadowFormat(device_.physical,size)==VK_FORMAT_UNDEFINED)throw std::invalid_argument("Requested shadow format unsupported");
    if(percent==scale_ && size==shadowSize_){lastQualityMs_=0;lastQualityImagePeakBytes_=0;return;}
    if(!swapchain_ || recreate_)throw painter::quality::QualityUnavailable("Quality change unavailable during surface recreation");
    const bool changeShadow=size!=shadowSize_;
    std::unique_ptr<ShadowPass> candidate;
    if(changeShadow && size){candidate=std::make_unique<ShadowPass>(device_);candidate->initialize(size,shaderDir_);}
    const auto oldShadowBytes=shadow_?shadow_->allocationBytes():0;
    const auto candidateShadowBytes=candidate?candidate->allocationBytes():0;
    const auto* selected=changeShadow?candidate.get():shadow_.get();
    // No acquired image or frame recording at this call site. Do not retire WSI.
    waitIdle();
    swapchain_->reconfigure(cameraLayout_,textures_.layout(),shaderDir_,lighting_,
        selected?selected->descriptorLayout():VK_NULL_HANDLE,painterly_,hybrid_,environment_.enabled,hud_,percent,forceComposite_,softShadow_ && selected!=nullptr,animeTone_,environment_.panoramaMaterial != UINT32_MAX);
    const auto peakImageBytes=swapchain_->lastPeakRenderBytes()+oldShadowBytes+candidateShadowBytes;
    // Old render resources have already been destroyed; only now release old shadow.
    if(changeShadow)shadow_.swap(candidate);
    scale_=percent;shadowSize_=size;
    resetTimingWindows();
    lastQualityImagePeakBytes_=peakImageBytes;
    lastQualityMs_=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
}
void Renderer::setScale(unsigned percent) { applyRenderQuality(percent,shadowSize_); }
void Renderer::resetTimingWindows() {
    timingCount_=0;lastGpuMs_=-1;timings_.clear();
    if(swapchain_)swapchain_->resetDisplayTiming();
    for(auto& samples:passTimings_)samples.clear();
#ifdef __ANDROID__
    for(auto& samples:hostTimings_)samples.clear();
#endif
    for(auto& frame:frames_)frame.timestampPending=false;
}
void Renderer::setFpsCap(unsigned cap) {
    if(cap!=0 && cap!=30 && cap!=60)throw std::invalid_argument("Invalid FPS cap");
    if(cap!=fpsCap_){fpsCap_=cap;resetTimingWindows();}
}
void Renderer::setShadowSize(uint32_t size) { applyRenderQuality(scale_,size); }
void Renderer::waitIdle() {
    check(vkDeviceWaitIdle(device_.logical), "drain device");
    if (swapchain_) swapchain_->waitForPresents();
}

Renderer::~Renderer() {
    // Also drain during exception unwinding, including partially initialized frames.
    try { waitIdle(); }
    catch (const std::exception& error) { std::cerr << "Shutdown: " << error.what() << '\n'; }
    swapchain_.reset();
    shadow_.reset();
    vkDestroyQueryPool(device_.logical,queryPool_,nullptr);
    vkDestroyDescriptorPool(device_.logical, descriptorPool_, nullptr);
    vkDestroyDescriptorSetLayout(device_.logical, cameraLayout_, nullptr);
    vkDestroyCommandPool(device_.logical, pool_, nullptr);
    for (auto& frame : frames_) {
        vkDestroyFence(device_.logical, frame.submitted, nullptr);
        vkDestroySemaphore(device_.logical, frame.acquired, nullptr);
    }
}
