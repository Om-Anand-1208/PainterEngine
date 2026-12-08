#include "platform/Window.hpp"

#include <stdexcept>
#include <string>

namespace {
std::runtime_error sdlError(const char* operation) {
    return std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}
}

Window::Window(bool interactive) : interactive_(interactive) {
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#endif
    if (!SDL_Init(SDL_INIT_VIDEO)) throw sdlError("SDL_Init");
#ifdef __ANDROID__
    if (!SDL_AddEventWatch(watchLifecycle, this)) { SDL_Quit(); throw sdlError("SDL_AddEventWatch"); }
#endif
    window_ = SDL_CreateWindow("Painter Engine", 1280, 720,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window_) {
        auto error = sdlError("SDL_CreateWindow");
#ifdef __ANDROID__
        SDL_RemoveEventWatch(watchLifecycle, this);
#endif
        SDL_Quit();
        throw error;
    }
}

Window::~Window() {
#ifdef __ANDROID__
    SDL_RemoveEventWatch(watchLifecycle, this);
#endif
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
    if (!SDL_Vulkan_CreateSurface(window_, instance, nullptr, &surface)) {
#ifdef __ANDROID__
        throw AndroidSurfaceUnavailable(std::string("SDL_Vulkan_CreateSurface: ") + SDL_GetError());
#else
        throw sdlError("SDL_Vulkan_CreateSurface");
#endif
    }
    return surface;
}

VkExtent2D Window::drawableSize() const {
#ifdef __ANDROID__
    if (appSuspended_.load()) return {};
#endif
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
        if (!SDL_WaitEventTimeout(&event, 100)) return true;
    }
    bool hasEvent = suspended || SDL_PollEvent(&event);
    while (hasEvent) {
        switch (event.type) {
#ifdef __ANDROID__
        case SDL_EVENT_FINGER_DOWN:
            if (qualityEnabled_ && !appSuspended_.load()) {
                const auto id=static_cast<std::int64_t>(event.tfinger.fingerID);
                auto action=painter::quality::hit(event.tfinger.x,event.tfinger.y,qualityOpen_);
                if(qualityOpen_ || action==painter::quality::Action::open) {
                    if(menuFingers_.size()<32)menuFingers_.insert(id);
                    if(action==painter::quality::Action::open){cancelMobileInput();qualityOpen_=true;}
                    else if(action==painter::quality::Action::close){cancelMobileInput();qualityOpen_=false;}
                    else if(action!=painter::quality::Action::none)qualityAction_=action;
                    break;
                }
            }
            if (!appSuspended_.load() && (!touchDevice_ || *touchDevice_ == event.tfinger.touchID)) {
                touchDevice_=event.tfinger.touchID;
                if (exploration_) exploreTouch_.down(static_cast<std::int64_t>(event.tfinger.fingerID),{event.tfinger.x,event.tfinger.y});
                else touch_.down(static_cast<std::int64_t>(event.tfinger.fingerID),{event.tfinger.x,event.tfinger.y});
            }
            break;
        case SDL_EVENT_FINGER_MOTION:
            if (qualityOpen_ || menuFingers_.contains(static_cast<std::int64_t>(event.tfinger.fingerID))) break;
            if (!appSuspended_.load() && touchDevice_ && *touchDevice_ == event.tfinger.touchID) {
                if (exploration_) exploreTouch_.motion(static_cast<std::int64_t>(event.tfinger.fingerID),{event.tfinger.x,event.tfinger.y});
                else touch_.motion(static_cast<std::int64_t>(event.tfinger.fingerID),{event.tfinger.x,event.tfinger.y});
            }
            break;
        case SDL_EVENT_FINGER_UP:
            if(menuFingers_.erase(static_cast<std::int64_t>(event.tfinger.fingerID)) || qualityOpen_) break;
            if (touchDevice_ && *touchDevice_ == event.tfinger.touchID) {
                if (exploration_) exploreTouch_.up(static_cast<std::int64_t>(event.tfinger.fingerID));
                else touch_.up(static_cast<std::int64_t>(event.tfinger.fingerID));
            }
            break;
        case SDL_EVENT_FINGER_CANCELED:
        case SDL_EVENT_WILL_ENTER_BACKGROUND:
        case SDL_EVENT_DID_ENTER_BACKGROUND:
            cancelMobileInput(); menuFingers_.clear(); break;
        case SDL_EVENT_DID_ENTER_FOREGROUND:
            cancelMobileInput(); resized=true; break;
#endif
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
#ifndef __ANDROID__
            if (interactive_ && event.button.button == SDL_BUTTON_LEFT && SDL_GetKeyboardFocus() == window_
                && !SDL_GetWindowRelativeMouseMode(window_)) capture(true);
#endif
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (SDL_GetWindowRelativeMouseMode(window_)) input.look += glm::vec2(event.motion.xrel, event.motion.yrel);
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
        case SDL_EVENT_WINDOW_OCCLUDED:
        case SDL_EVENT_WINDOW_MINIMIZED:
        case SDL_EVENT_WINDOW_HIDDEN:
#ifdef __ANDROID__
            cancelMobileInput();
#endif
            if (SDL_GetWindowRelativeMouseMode(window_)) capture(false);
            input.look = {};
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESTORED:
        case SDL_EVENT_WINDOW_SHOWN:
#ifdef __ANDROID__
            cancelMobileInput();
#endif
            resized = true;
            break;
        }
        hasEvent = SDL_PollEvent(&event);
    }
#ifdef __ANDROID__
    if (!appSuspended_.load()) {
        int w=0,h=0;
        if (SDL_GetWindowSize(window_,&w,&h) && w>0 && h>0) {
            if (exploration_) {
                float aspect=float(w)/float(h);
                if (aspect != exploreAspect_) { exploreAspect_=aspect; exploreTouch_.resize(aspect); }
            } else {
                auto t=touch_.consume(float(w)/float(h));
                input.movement={t.right,0,t.forward}; input.look={t.lookX,t.lookY}; input.analog=true;
            }
        }
    }
#else
    input.movement = {held_[SDL_SCANCODE_D] - held_[SDL_SCANCODE_A],
                      held_[SDL_SCANCODE_SPACE] - (held_[SDL_SCANCODE_LCTRL] || held_[SDL_SCANCODE_RCTRL]),
                      held_[SDL_SCANCODE_W] - held_[SDL_SCANCODE_S]};
    input.fast = held_[SDL_SCANCODE_LSHIFT] || held_[SDL_SCANCODE_RSHIFT];
#endif
    return true;
}

#ifdef __ANDROID__
bool SDLCALL Window::watchLifecycle(void* userdata, SDL_Event* event) {
    auto& self=*static_cast<Window*>(userdata);
    if (event->type == SDL_EVENT_WILL_ENTER_BACKGROUND || event->type == SDL_EVENT_DID_ENTER_BACKGROUND)
        self.appSuspended_.store(true);
    else if (event->type == SDL_EVENT_DID_ENTER_FOREGROUND)
        self.appSuspended_.store(false);
    return true;
}
#endif
