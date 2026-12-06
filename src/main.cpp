#include "platform/Window.hpp"
#include "scene/Glb.hpp"
#include "render/Renderer.hpp"
#include <SDL3/SDL_main.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <chrono>
#include <charconv>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
struct Options {
    uint64_t frames{};
    bool reverseDrawOrder{};
    std::filesystem::path asset;
    bool lighting{};
    bool lightingScene{};
    bool shadows{};
    bool benchmark{};
    uint32_t shadowSize{1024};
};

Options parse(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        std::string_view flag(argv[i]);
        if (flag == "--benchmark") { options.benchmark = true; continue; }
        if (flag == "--reverse-draw-order") {
            options.reverseDrawOrder = true;
            continue;
        }
        if (flag == "--asset" && i + 1 < argc) {
            options.asset = argv[++i];
            if (options.asset.empty()) throw std::runtime_error("Asset path is empty");
            continue;
        }
        if (flag == "--lighting" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if (value == "legacy") { options.lighting = false; options.shadows = false; }
            else if (value == "lit") { options.lighting = true; options.shadows = false; }
            else if (value == "shadow") { options.lighting = true; options.shadows = true; }
            else throw std::runtime_error("Unknown lighting mode");
            continue;
        }
        if (flag == "--shadow-size" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),options.shadowSize);
            if (error != std::errc{} || end != value.data()+value.size() || (options.shadowSize!=512 && options.shadowSize!=1024 && options.shadowSize!=2048)) throw std::runtime_error("Shadow size must be 512, 1024 or 2048");
            continue;
        }
        if (flag == "--scene" && i + 1 < argc) {
            if (std::string_view(argv[++i]) != "lighting") throw std::runtime_error("Unknown scene");
            options.lightingScene = true;
            continue;
        }
        if (flag == "--help") {
            std::cout << "Usage: painter_engine [--frames positive-integer] [--reverse-draw-order] [--asset PATH] [--scene lighting] [--lighting legacy|lit|shadow] [--shadow-size 512|1024|2048]\n";
            std::exit(0);
        }
        if (flag == "--frames" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), options.frames);
            if (error == std::errc{} && end == value.data() + value.size() && options.frames) continue;
        }
        throw std::runtime_error("Usage: painter_engine [--frames positive-integer] [--reverse-draw-order] [--asset PATH] [--scene lighting] [--lighting legacy|lit|shadow] [--shadow-size 512|1024|2048]");
    }
    if (options.lightingScene && !options.asset.empty()) throw std::runtime_error("--scene conflicts with --asset");
    return options;
}

void run(Options options, std::atomic_uint& validationErrors) {
    const auto limit = options.frames;
    Camera camera;
    MeshRegistry registry;
    Materials materials;
    std::vector<DrawItem> scene;
    if (options.asset.empty()) {
        for (auto shape : {Shape::Plane, Shape::Cube, Shape::Sphere})
            registry.add(makeMesh(shape), "built-in");
        scene = makeScene();
        if (options.lightingScene) {
            auto model = glm::translate(glm::mat4(1), glm::vec3(-1.5f, 0.8f, 2.8f));
            model = glm::scale(model, glm::vec3(0.7f, 1.6f, 0.7f));
            scene.push_back({static_cast<uint32_t>(Shape::Cube), {model, glm::vec4(0.75f,0.68f,0.48f,1)}});
            auto receiver = glm::translate(glm::mat4(1), glm::vec3(-1.5f, 0.15f, 2.8f));
            receiver = glm::scale(receiver, glm::vec3(2.5f, 0.3f, 2.5f));
            scene.push_back({static_cast<uint32_t>(Shape::Cube), {receiver, glm::vec4(0.5f,0.55f,0.65f,1)}});
        }
    } else {
        auto imported = loadGlb(options.asset);
        registry = std::move(imported.meshes);
        materials = std::move(imported.materials);
        glm::vec3 minimum(std::numeric_limits<float>::max());
        glm::vec3 maximum(std::numeric_limits<float>::lowest());
        for (const auto& item : imported.items) {
            scene.push_back({item.mesh, item.object, item.material});
            const auto& mesh = registry.at(item.mesh);
            for (int corner = 0; corner < 8; ++corner) {
                glm::vec3 p(corner & 1 ? mesh.maximum.x : mesh.minimum.x,
                            corner & 2 ? mesh.maximum.y : mesh.minimum.y,
                            corner & 4 ? mesh.maximum.z : mesh.minimum.z);
                auto world = glm::vec3(item.object.model * glm::vec4(p, 1));
                minimum = glm::min(minimum, world);
                maximum = glm::max(maximum, world);
            }
        }
        camera.fit(minimum, maximum);
    }
    std::cout << "Scene: " << scene.size() << " instances\n";
    Window window(!limit);
    if (options.reverseDrawOrder) std::ranges::reverse(scene);
    std::cout << "SDL video driver: " << SDL_GetCurrentVideoDriver() << '\n';
    Device device;
    device.initialize(window, validationErrors);
    const char* base = SDL_GetBasePath();
    if (!base) throw std::runtime_error(std::string("SDL_GetBasePath: ") + SDL_GetError());
    Renderer renderer(device, std::filesystem::path(base) / "shaders");
    renderer.initialize(registry, materials, options.lighting, {}, options.shadows ? options.shadowSize : 0, options.benchmark);

    uint64_t presented = 0;
    bool suspended = false;
    auto previous = std::chrono::steady_clock::now();
    while (!limit || presented < limit) {
        bool resized = false;
        CameraInput input;
        if (!window.poll(resized, suspended, input)) break;
        const auto now = std::chrono::steady_clock::now();
        const float seconds = suspended ? 0.0f : std::chrono::duration<float>(now - previous).count();
        previous = now;
        auto pixels = window.drawableSize();
        bool zeroSize = !pixels.width || !pixels.height;
        if (zeroSize != suspended) std::cout << (zeroSize ? "Presentation suspended\n" : "Presentation resumed\n");
        resized = resized || suspended;
        suspended = zeroSize;
        if (suspended) continue;
        if (!limit) camera.update(input, seconds);
        if (renderer.draw(pixels, resized, camera, scene)) ++presented;
        else SDL_Delay(8);
    }
    renderer.waitIdle();
    renderer.reportTimings();
    std::cout << "Presented " << presented << " frames\n";
    if (limit && presented < limit) throw std::runtime_error("Window closed before frame limit");
}
}

int main(int argc, char** argv) {
    try {
        std::atomic_uint validationErrors{};
        run(parse(argc, argv), validationErrors);
        if (auto count = validationErrors.load()) {
            std::cerr << count << " validation warnings or errors\n";
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
