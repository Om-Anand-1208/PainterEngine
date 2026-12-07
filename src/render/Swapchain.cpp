#include "render/Swapchain.hpp"

#include <algorithm>
#include <iostream>
#ifdef __ANDROID__
#include <android/log.h>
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

bool Swapchain::initialize(VkExtent2D pixels, VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout, const std::filesystem::path& shaderDir, bool lighting, VkDescriptorSetLayout shadowLayout, bool painterly, bool hybrid, bool environment, bool hud) {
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
    pipeline_.initialize(format.format, device_.depthFormat, cameraLayout, textureLayout, shaderDir, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, false, false, false, lighting, shadowLayout, painterly, hybrid, environment, hud);
    images_.resize(images.size());
    for (size_t i = 0; i < images.size(); ++i) {
        auto& target = images_[i];
        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = images[i];
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = format.format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        check(vkCreateImageView(device_.logical, &view, nullptr, &target.view), "create swapchain image view");
        target.depth.create(device_, extent_, device_.depthFormat);
        const VkImageView attachments[]{target.view, target.depth.view};
        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass = pipeline_.renderPass();
        fb.attachmentCount = 2;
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

void Swapchain::record(VkCommandBuffer cmd, uint32_t index, const SceneDraw& draw) const {
    pipeline_.record(cmd, images_[index].framebuffer, extent_, draw);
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
    auto result = vkQueuePresentKHR(device_.present, &info);
    // WSI rejection still enqueues the presentation synchronization operations.
    target.pending = target.presentFence && (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR
        || result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_ERROR_SURFACE_LOST_KHR);
    return result;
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
    vkDestroySwapchainKHR(device_.logical, chain_, nullptr);
}
