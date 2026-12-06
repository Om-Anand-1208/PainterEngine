#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <vector>
#include <array>
#include "scene/Camera.hpp"

class Window {
public:
    explicit Window(bool interactive = true);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    std::vector<const char*> instanceExtensions() const;
    VkSurfaceKHR createSurface(VkInstance instance) const;
    VkExtent2D drawableSize() const;
    // Handles queued events. When suspended, sleep until the next event.
    bool poll(bool& resized, bool suspended, CameraInput& input);

private:
    void capture(bool enabled);
    SDL_Window* window_{};
    bool interactive_;
    std::array<bool, SDL_SCANCODE_COUNT> held_{};
};
