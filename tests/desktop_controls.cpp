// Opt-in desktop check. SDL input is injected only into this process.
#include "platform/Window.hpp"
#include "render/Renderer.hpp"
#include <SDL3/SDL_main.h>
#include <iostream>

namespace {
void expect(bool ok, const char* operation) {
    if (!ok) throw std::runtime_error(operation);
}

void push(SDL_Event event) {
    expect(SDL_PushEvent(&event), SDL_GetError());
}

void key(SDL_Scancode code, bool pressed) {
    SDL_Event event{};
    event.type = pressed ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = code;
    event.key.key = SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, true);
    push(event);
}

void run(std::atomic_uint& errors) {
    Window window;
    Device device;
    device.initialize(window, errors);
    Renderer renderer(device, std::filesystem::path(SDL_GetBasePath()) / "shaders");
    MeshRegistry registry;
    for (auto shape : {Shape::Plane, Shape::Cube, Shape::Sphere})
        registry.add(makeMesh(shape), "built-in");
    Materials materials;
    renderer.initialize(registry, materials);
    Camera camera;
    const auto scene = makeScene();
    bool resized = true;
    CameraInput input;
    auto step = [&] {
        expect(window.poll(resized, false, input), "Unexpected quit event");
        camera.update(input, 1.0f / 60);
        auto size = window.drawableSize();
        if (size.width && size.height) {
            renderer.draw(size, resized, camera, scene);
            resized = false;
        }
    };
    auto until = [&](auto condition, const char* failure) {
        Uint64 deadline = SDL_GetTicks() + 3000;
        do {
            step();
            if (condition()) return;
            SDL_Delay(10);
        } while (SDL_GetTicks() < deadline);
        throw std::runtime_error(failure);
    };
    until([] { return SDL_GetKeyboardFocus() != nullptr; }, "Window needs keyboard focus");
    auto* native = SDL_GetKeyboardFocus();
    auto captured = [&] { return SDL_GetWindowRelativeMouseMode(native); };
    SDL_Event click{};
    click.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    click.button.button = SDL_BUTTON_LEFT;
    push(click);
    until(captured, "Click failed to capture");
    SDL_Event look{};
    look.type = SDL_EVENT_MOUSE_MOTION;
    look.motion.xrel = 21;
    look.motion.yrel = -8;
    push(look);
    key(SDL_SCANCODE_W, true);
    key(SDL_SCANCODE_D, true);
    key(SDL_SCANCODE_SPACE, true);
    key(SDL_SCANCODE_LSHIFT, true);
    auto before = camera.view();
    until([&] { return input.movement == glm::vec3(1, 1, 1) && input.fast; }, "Forward/right/up/boost");
    expect(input.look == glm::vec2(21, -8) && before != camera.view(), "Relative look and movement");

    key(SDL_SCANCODE_W, false);
    key(SDL_SCANCODE_D, false);
    key(SDL_SCANCODE_SPACE, false);
    key(SDL_SCANCODE_LSHIFT, false);
    key(SDL_SCANCODE_A, true);
    key(SDL_SCANCODE_S, true);
    key(SDL_SCANCODE_RCTRL, true);
    until([&] { return input.movement == glm::vec3(-1, -1, -1) && !input.fast; }, "Left/down/back");

    key(SDL_SCANCODE_ESCAPE, true);
    until([&] { return !captured(); }, "Escape failed to release the pointer");
    expect(input.movement == glm::vec3(0), "Release left stale movement");
    push(click);
    until(captured, "Click failed to recapture");
    SDL_Event focus{};
    focus.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    push(focus);
    until([&] { return !captured(); }, "Focus loss failed to release the pointer");
    std::cout << "SDL camera controls passed (" << SDL_GetCurrentVideoDriver() << ")\n";

    auto old = window.drawableSize();
    expect(SDL_SetWindowSize(native, 860, 560), SDL_GetError());
    until([&] { auto s = window.drawableSize(); return s.width && s.width != old.width; }, "Resize timed out");
    step();
    renderer.waitIdle();
    std::cout << "Resized viewport and drained the renderer\n";
}
}

int main(int, char**) {
    try {
        std::atomic_uint errors{};
        run(errors);
        return errors.load() ? 1 : 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
