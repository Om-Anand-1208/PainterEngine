#include "render/Renderer.hpp"
#include "scene/DrawValidation.hpp"
#include "scene/ShadowProjection.hpp"

#include <iostream>
#include <algorithm>
#include <vector>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#ifdef __ANDROID__
#include "platform/mobile/android_log.hpp"
#endif

void Renderer::initialize(const MeshRegistry& registry, const Materials& materials, bool lighting, LightConfig light, uint32_t shadowSize, bool benchmark, bool painterly, bool hybrid, bool coverageMips, m8a::Config environment, std::span<const DrawItem> shadowFitItems, bool hud) {
    if (hybrid && !painterly) throw std::invalid_argument("Hybrid mode requires artistic pipeline");
    environment_ = m8a::validated(environment);
    if (environment_.enabled && !lighting) throw std::invalid_argument("Environment requires lit or shadow lighting");
    if (!shadowFitItems.empty() && !shadowSize) throw std::invalid_argument("Local shadow fit requires shadows");
    shadowFitItems_.assign(shadowFitItems.begin(),shadowFitItems.end());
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
            VkQueryPoolCreateInfo query{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; query.queryType=VK_QUERY_TYPE_TIMESTAMP; query.queryCount=4;
            check(vkCreateQueryPool(device_.logical,&query,nullptr,&queryPool_),"create timestamp query pool");
            timings_.reserve(4096);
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
        if (hud_) frame.hudBuffer.create(device_, 4096 * sizeof(painter::explore::HudVertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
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
    if (resized || recreate_) {
        if (swapchain_) {
            waitIdle();
            swapchain_.reset();
        }
        auto replacement = std::make_unique<Swapchain>(device_);
        if (!replacement->initialize(pixels, cameraLayout_, textures_.layout(), shaderDir_, lighting_, shadow_ ? shadow_->descriptorLayout() : VK_NULL_HANDLE, painterly_, hybrid_, environment_.enabled, hud_)) {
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
    if (environment_.enabled) {
        const auto inverse = glm::inverse(uniform.viewProjection);
        std::array<float,16> matrix{};
        std::copy_n(glm::value_ptr(inverse), matrix.size(), matrix.begin());
        const auto eye = camera.position();
        uniform.environment = m8a::makeTail(environment_, {eye.x, eye.y, eye.z}, matrix);
    }
    auto& frame = frames_[nextFrame_];
    check(vkWaitForFences(device_.logical, 1, &frame.submitted, VK_TRUE, UINT64_MAX), "wait for frame slot");
    collectTiming(nextFrame_);
    if (!hud.empty()) {
        if (!hud_ || hud.size()>4096) throw std::runtime_error("Invalid HUD vertices");
        frame.hudBuffer.write(std::as_bytes(hud));
    }
    uint32_t image{};
    // A finite timeout lets SDL process close/minimize events when presentation stalls.
    auto acquired = vkAcquireNextImageKHR(device_.logical, swapchain_->handle(), 50'000'000,
        frame.acquired, VK_NULL_HANDLE, &image);
    if (acquired == VK_TIMEOUT || acquired == VK_NOT_READY) return false;
    if (acquired == VK_ERROR_OUT_OF_DATE_KHR) {
        recreate_ = true;
        return false;
    }
    if (acquired != VK_SUBOPTIMAL_KHR) check(acquired, "acquire swapchain image");

    check(vkResetCommandBuffer(frame.cmd, 0), "reset command buffer");
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(frame.cmd, &begin), "begin command buffer");
    if (queryPool_) { vkCmdResetQueryPool(frame.cmd,queryPool_,uint32_t(nextFrame_*2),2); vkCmdWriteTimestamp(frame.cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,queryPool_,uint32_t(nextFrame_*2)); }
    frame.cameraBuffer.write(std::as_bytes(std::span(&uniform, 1)));
    if (shadow_) shadow_->record(frame.cmd, nextFrame_, lightViewProjection, meshes_, items, textures_);
    swapchain_->record(frame.cmd, image, {meshes_, items, frame.cameraSet, textures_, shadow_ ? shadow_->descriptor(nextFrame_) : VK_NULL_HANDLE, hud.empty() ? VK_NULL_HANDLE : frame.hudBuffer.handle(), static_cast<uint32_t>(hud.size())});
    if (queryPool_) vkCmdWriteTimestamp(frame.cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,queryPool_,uint32_t(nextFrame_*2+1));
    check(vkEndCommandBuffer(frame.cmd), "end command buffer");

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
    check(vkQueueSubmit(device_.graphics, 1, &submit, frame.submitted), "submit scene");
    if (queryPool_) frame.timestampPending=true;
    auto presented = swapchain_->present(image);
    if (presented != VK_SUBOPTIMAL_KHR && presented != VK_ERROR_OUT_OF_DATE_KHR)
        check(presented, "present image");
    recreate_ = acquired == VK_SUBOPTIMAL_KHR || presented != VK_SUCCESS;
    nextFrame_ = (nextFrame_ + 1) % frames_.size();
    return presented != VK_ERROR_OUT_OF_DATE_KHR;
}

void Renderer::collectTiming(size_t slot) {
    auto& frame=frames_[slot];
    if (!queryPool_ || !frame.timestampPending) return;
    uint64_t values[2]{};
    check(vkGetQueryPoolResults(device_.logical,queryPool_,uint32_t(slot*2),2,sizeof(values),values,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WAIT_BIT),"read GPU timestamps");
    uint64_t mask=timestampBits_>=64 ? UINT64_MAX : ((uint64_t(1)<<timestampBits_)-1);
    auto ticks=(values[1]-values[0])&mask;
    if (timingCount_++ >= 30 && timings_.size()<timings_.capacity()) timings_.push_back(double(ticks)*timestampPeriod_/1e6);
#ifdef __ANDROID__
    if (timings_.size() >= 300) {
        painter::mobile::logFrameSummary("gpu",painter::mobile::summarize(timings_,1000.0/30.0));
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
