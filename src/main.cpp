#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <iostream>
#include <vector>
int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::cerr << SDL_GetError(); return 1; }
    auto* window = SDL_CreateWindow("Painter Engine - bootstrap", 1280, 720, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    if (!window) { std::cerr << SDL_GetError(); SDL_Quit(); return 1; }
    Uint32 count = 0;
    auto extensions = SDL_Vulkan_GetInstanceExtensions(&count);
    VkApplicationInfo app{}; app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; app.pApplicationName = "Painter Engine"; app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; info.pApplicationInfo = &app; info.enabledExtensionCount = count; info.ppEnabledExtensionNames = extensions;
    VkInstance instance = VK_NULL_HANDLE;
    if (!extensions || vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) { std::cerr << "Vulkan instance failed\n"; SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) { std::cerr << SDL_GetError(); vkDestroyInstance(instance, nullptr); SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    uint32_t n = 0; vkEnumeratePhysicalDevices(instance, &n, nullptr);
    std::vector<VkPhysicalDevice> devices(n); if(n) vkEnumeratePhysicalDevices(instance, &n, devices.data());
    for (auto device : devices) { VkPhysicalDeviceProperties p{}; vkGetPhysicalDeviceProperties(device, &p); std::cout << p.deviceName << '\n'; }
    std::cout << "Bootstrap only: no swapchain or drawing yet.\n";
    bool running = n > 0; while (running) { SDL_Event e; while(SDL_PollEvent(&e)) { if(e.type == SDL_EVENT_QUIT || (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE)) running = false; } SDL_Delay(16); }
    vkDestroySurfaceKHR(instance, surface, nullptr); vkDestroyInstance(instance, nullptr); SDL_DestroyWindow(window); SDL_Quit(); return n ? 0 : 1;
}
