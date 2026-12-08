#include "render/Device.hpp"
#include "render/Depth.hpp"
#include "platform/Window.hpp"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <optional>

namespace {
bool hasExtension(const std::vector<VkExtensionProperties>& available, const char* name) {
    return std::ranges::any_of(available, [name](const auto& ext) {
        return std::strcmp(ext.extensionName, name) == 0;
    });
}

#ifdef PAINTER_VALIDATION
VKAPI_ATTR VkBool32 VKAPI_CALL onValidation(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
        VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* message, void* user) {
    if (severity & (VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT))
        ++*static_cast<std::atomic_uint*>(user);
    std::cerr << "[Vulkan validation] " << message->pMessage << '\n';
    return VK_FALSE;
}
#endif

struct Queues { uint32_t graphics, present; };

std::optional<Queues> findQueues(VkPhysicalDevice gpu, VkSurfaceKHR surface) {
    uint32_t count{};
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, families.data());
    std::optional<uint32_t> graphics, present;
    for (uint32_t i = 0; i < count; ++i) {
        if (!families[i].queueCount) continue;
        VkBool32 canPresent{};
        check(vkGetPhysicalDeviceSurfaceSupportKHR(gpu, i, surface, &canPresent), "query present support");
        bool canDraw = families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT;
        if (canDraw && canPresent) return Queues{i, i};
        if (canDraw && !graphics) graphics = i;
        if (canPresent && !present) present = i;
    }
    if (graphics && present) return Queues{*graphics, *present};
    return {};
}

int deviceRank(VkPhysicalDeviceType type) {
    switch (type) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return 4;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return 3;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return 2;
    case VK_PHYSICAL_DEVICE_TYPE_CPU: return 0;
    default: return 1;
    }
}
}

void Device::initialize(const Window& window, [[maybe_unused]] std::atomic_uint& validationErrors) {
    auto extensions = window.instanceExtensions();
    auto available = enumerate<VkExtensionProperties>("enumerate instance extensions", [](auto* n, auto out) {
        return vkEnumerateInstanceExtensionProperties(nullptr, n, out);
    });
    bool surfaceMaintenance = hasExtension(available, VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME)
        && hasExtension(available, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
    if (surfaceMaintenance) {
        extensions.push_back(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
        extensions.push_back(VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME);
    }

    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "Painter Engine";
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instanceInfo.pApplicationInfo = &app;
#ifdef PAINTER_VALIDATION
    constexpr const char* layer = "VK_LAYER_KHRONOS_validation";
    auto layers = enumerate<VkLayerProperties>("enumerate instance layers", vkEnumerateInstanceLayerProperties);
    if (!std::ranges::any_of(layers, [layer](const auto& p) { return std::strcmp(p.layerName, layer) == 0; }))
        throw std::runtime_error("Debug requires VK_LAYER_KHRONOS_validation");
    if (!hasExtension(available, VK_EXT_DEBUG_UTILS_EXTENSION_NAME))
        throw std::runtime_error("Debug requires VK_EXT_debug_utils");
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    VkDebugUtilsMessengerCreateInfoEXT debug{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    debug.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    debug.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
        | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    debug.pfnUserCallback = onValidation;
    debug.pUserData = &validationErrors;
    instanceInfo.pNext = &debug;
    instanceInfo.enabledLayerCount = 1;
    instanceInfo.ppEnabledLayerNames = &layer;
#endif
    instanceInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    instanceInfo.ppEnabledExtensionNames = extensions.data();
    check(vkCreateInstance(&instanceInfo, nullptr, &instance), "create Vulkan 1.1 instance");
#ifdef PAINTER_VALIDATION
    auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    if (!create) throw std::runtime_error("vkCreateDebugUtilsMessengerEXT unavailable");
    check(create(instance, &debug, nullptr, &messenger_), "create validation messenger");
    std::cout << "Khronos validation enabled\n";
#endif
    surface = window.createSurface(instance);
    auto devices = enumerate<VkPhysicalDevice>("enumerate devices", [&](auto* n, auto out) {
        return vkEnumeratePhysicalDevices(instance, n, out);
    });
    int best = -1;
    for (auto gpu : devices) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(gpu, &props);
        auto queues = findQueues(gpu, surface);
        auto supported = enumerate<VkExtensionProperties>("enumerate device extensions", [&](auto* n, auto out) {
            return vkEnumerateDeviceExtensionProperties(gpu, nullptr, n, out);
        });
        if (props.apiVersion < VK_API_VERSION_1_1 || !queues
                || !hasExtension(supported, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) continue;
        uint32_t formats{}, modes{};
        check(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &formats, nullptr), "query format count");
        check(vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &modes, nullptr), "query present mode count");
        VkSurfaceCapabilitiesKHR caps{};
        check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &caps), "query surface capabilities");
        if (!formats || !modes || !(caps.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) continue;

        const auto depth = selectDepthFormat(gpu);
        if (depth == VK_FORMAT_UNDEFINED) continue;
        int score = 2 * deviceRank(props.deviceType) + (queues->graphics == queues->present);
        if (score <= best) continue;
        best = score;
        physical = gpu;
        depthFormat = depth;
        graphicsFamily = queues->graphics;
        presentFamily = queues->present;
        presentFences = surfaceMaintenance && hasExtension(supported, VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME);
#ifdef __ANDROID__
        displayTiming=hasExtension(supported,VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME);
#endif
    }
    if (!physical) throw std::runtime_error("No Vulkan 1.1 device with graphics, presentation and a usable swapchain");

    float priority = 1.0f;
    VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queue.queueCount = 1;
    queue.pQueuePriorities = &priority;
    queue.queueFamilyIndex = graphicsFamily;
    std::vector<VkDeviceQueueCreateInfo> queues{queue};
    if (presentFamily != graphicsFamily) {
        queue.queueFamilyIndex = presentFamily;
        queues.push_back(queue);
    }

    std::vector<const char*> required{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    if(displayTiming)required.push_back(VK_GOOGLE_DISPLAY_TIMING_EXTENSION_NAME);
    VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    VkPhysicalDeviceSwapchainMaintenance1FeaturesEXT maintenance{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_EXT};
    if (presentFences) {
        VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        features.pNext = &maintenance;
        vkGetPhysicalDeviceFeatures2(physical, &features);
        presentFences = maintenance.swapchainMaintenance1;
        if (presentFences) {
            required.push_back(VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME);
            info.pNext = &maintenance;
        }
    }
    info.queueCreateInfoCount = static_cast<uint32_t>(queues.size());
    info.pQueueCreateInfos = queues.data();
    info.enabledExtensionCount = static_cast<uint32_t>(required.size());
    info.ppEnabledExtensionNames = required.data();
    check(vkCreateDevice(physical, &info, nullptr, &logical), "create logical device");
    if(displayTiming){
        getPastPresentationTiming=reinterpret_cast<PFN_vkGetPastPresentationTimingGOOGLE>(vkGetDeviceProcAddr(logical,"vkGetPastPresentationTimingGOOGLE"));
        if(!getPastPresentationTiming)displayTiming=false;
    }
    vkGetDeviceQueue(logical, graphicsFamily, 0, &graphics);
    vkGetDeviceQueue(logical, presentFamily, 0, &present);
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical, &props);
    std::cout << "Device: " << props.deviceName << " | graphics family " << graphicsFamily
              << " | present family " << presentFamily << " | present fences " << (presentFences ? "on" : "off") << '\n';
}

Device::~Device() {
    if (logical) vkDestroyDevice(logical, nullptr);
    if (surface) SDL_Vulkan_DestroySurface(instance, surface, nullptr);
    if (messenger_) {
        auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        destroy(instance, messenger_, nullptr);
    }
    if (instance) vkDestroyInstance(instance, nullptr);
}
