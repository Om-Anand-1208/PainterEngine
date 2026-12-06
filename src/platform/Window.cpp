#include "platform/Window.hpp"

#include <stdexcept>
#include <string>

namespace {
std::runtime_error sdlError(const char* operation) {
    return std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}
}

Window::Window(bool interactive) : interactive_(interactive) {
    if (!SDL_Init(SDL_INIT_VIDEO)) throw sdlError("SDL_Init");
    window_ = SDL_CreateWindow("Painter Engine", 1280, 720,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window_) {
        auto error = sdlError("SDL_CreateWindow");
        SDL_Quit();
        throw error;
    }
}

Window::~Window() {
    SDL_DestroyWindow(window_);
    SDL_Quit();
}

std::vector<const char*> Window::instanceExtensions() const {
    Uint32 count{};
    auto names = SDL_Vulkan_GetInstanceExtensions(&count);
    if (!names) throw sdlError("SDL_Vulkan_GetInstanceExtensions");
    return {names, names + count};
}

VkSurfaceKHR Window::createSurface(VkInstance instance) const {
    VkSurfaceKHR surface{};
    if (!SDL_Vulkan_CreateSurface(window_, instance, nullptr, &surface))
        throw sdlError("SDL_Vulkan_CreateSurface");
    return surface;
}

VkExtent2D Window::drawableSize() const {
    if (SDL_GetWindowFlags(window_) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED)) return {};
    int width{}, height{};
    if (!SDL_GetWindowSizeInPixels(window_, &width, &height))
        throw sdlError("SDL_GetWindowSizeInPixels");
    return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
}

void Window::capture(bool enabled) {
    if (!SDL_SetWindowRelativeMouseMode(window_, enabled)) throw sdlError("set relative mouse mode");
    held_.fill(false);
}

bool Window::poll(bool& resized, bool suspended, CameraInput& input) {
    input = CameraInput{};
    SDL_Event event;
    if (suspended) {
        if (!SDL_WaitEvent(&event)) throw sdlError("SDL_WaitEvent");
    }
    bool hasEvent = suspended || SDL_PollEvent(&event);
    while (hasEvent) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            return false;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE && !event.key.repeat) {
                if (!SDL_GetWindowRelativeMouseMode(window_)) return false;
                capture(false);
                input.look = {};
            } else if (SDL_GetWindowRelativeMouseMode(window_) && event.key.scancode < held_.size()) {
                held_[event.key.scancode] = event.type == SDL_EVENT_KEY_DOWN;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (interactive_ && event.button.button == SDL_BUTTON_LEFT && SDL_GetKeyboardFocus() == window_
                && !SDL_GetWindowRelativeMouseMode(window_)) capture(true);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (SDL_GetWindowRelativeMouseMode(window_)) input.look += glm::vec2(event.motion.xrel, event.motion.yrel);
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
        case SDL_EVENT_WINDOW_OCCLUDED:
        case SDL_EVENT_WINDOW_MINIMIZED:
        case SDL_EVENT_WINDOW_HIDDEN:
            if (SDL_GetWindowRelativeMouseMode(window_)) capture(false);
            input.look = {};
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESTORED:
        case SDL_EVENT_WINDOW_SHOWN:
            resized = true;
            break;
        }
        hasEvent = SDL_PollEvent(&event);
    }
    input.movement = {held_[SDL_SCANCODE_D] - held_[SDL_SCANCODE_A],
                      held_[SDL_SCANCODE_SPACE] - (held_[SDL_SCANCODE_LCTRL] || held_[SDL_SCANCODE_RCTRL]),
                      held_[SDL_SCANCODE_W] - held_[SDL_SCANCODE_S]};
    input.fast = held_[SDL_SCANCODE_LSHIFT] || held_[SDL_SCANCODE_RSHIFT];
    return true;
}
