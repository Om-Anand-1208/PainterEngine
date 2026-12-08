#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <vector>
#include <array>
#include "scene/Camera.hpp"
#ifdef __ANDROID__
#include "platform/mobile/mobile_input.hpp"
#include "platform/mobile/explore.hpp"
#include "render/quality/quality.hpp"
#include <unordered_set>
#include <atomic>
#include <optional>
#include <stdexcept>
struct AndroidSurfaceUnavailable : std::runtime_error { using std::runtime_error::runtime_error; };
#endif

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
#ifdef __ANDROID__
    void cancelMobileInput() { touch_.cancel(); exploreTouch_.cancel(); touchDevice_.reset(); }
    void setExploration(bool enabled) { exploration_=enabled; cancelMobileInput(); }
    painter::explore::Touch& explorationTouch() { return exploreTouch_; }
    void enableQualityMenu(bool enabled) { qualityEnabled_=enabled; }
    bool qualityMenuOpen() const { return qualityOpen_; }
    painter::quality::Action takeQualityAction() { auto action=qualityAction_;qualityAction_=painter::quality::Action::none;return action; }
#endif

private:
    void capture(bool enabled);
    SDL_Window* window_{};
    bool interactive_;
    std::array<bool, SDL_SCANCODE_COUNT> held_{};
#ifdef __ANDROID__
    static bool SDLCALL watchLifecycle(void* userdata, SDL_Event* event);
    std::atomic_bool appSuspended_{false};
    painter::mobile::Touch touch_;
    painter::explore::Touch exploreTouch_;
    bool exploration_{};
    bool qualityEnabled_{},qualityOpen_{};
    painter::quality::Action qualityAction_{painter::quality::Action::none};
    std::unordered_set<std::int64_t> menuFingers_;
    float exploreAspect_{};
    std::optional<SDL_TouchID> touchDevice_;
#endif
};
