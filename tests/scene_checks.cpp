#include "scene/Camera.hpp"
#include "scene/Scene.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void checkMeshes() {
    for (Shape shape : {Shape::Plane, Shape::Cube, Shape::Sphere}) {
        auto mesh = makeMesh(shape);
        validateMesh(mesh);
        for (size_t i = 0; i < mesh.indices.size(); i += 3) {
            const auto& a = mesh.vertices.at(mesh.indices[i]);
            const auto& b = mesh.vertices.at(mesh.indices[i+1]);
            const auto& c = mesh.vertices.at(mesh.indices[i+2]);
            auto winding = glm::cross(b.position - a.position, c.position - a.position);
            require(glm::dot(winding, a.normal + b.normal + c.normal) > 0, "degenerate or inward triangle");
        }
        mesh.indices[0] = static_cast<uint32_t>(mesh.vertices.size());
        try { validateMesh(mesh); }
        catch (const std::out_of_range&) { continue; }
        throw std::runtime_error("invalid mesh accepted");
    }
    size_t cubes = 0;
    for (auto item : makeScene()) {
        require(glm::determinant(item.object.model) > 0, "invalid or reflected model");
        if (item.mesh == static_cast<uint32_t>(Shape::Cube)) ++cubes;
        glm::vec4 origin = item.object.model * glm::vec4(0, 0, 0, 1);
        for (int i = 0; i < 4; ++i) require(std::isfinite(origin[i]), "nonfinite transform");
    }
    require(cubes >= 3, "expected shared cube mesh instances");
}

void checkCamera() {
    auto projection = Camera::projection(1.5f);
    auto depth = [&](float z) {
        auto clip = projection * glm::vec4(0, 0, z, 1);
        return clip.z / clip.w;
    };
    require(std::abs(depth(-0.25f)) < 1e-5f && std::abs(depth(-120.0f)-1) < 1e-5f, "clip depth");
    require(projection[1][1] < 0 && projection[0][0] > 0, "projection orientation");
    require(Camera::projection(2)[0][0] < projection[0][0], "aspect correction");

    Camera normal, fast, paused;
    auto position = [](const Camera& c) { return glm::vec3(glm::inverse(c.view())[3]); };
    auto start = position(normal);
    CameraInput input;
    input.movement = {1, 0, 1};
    normal.update(input, 0.025f);
    input.fast = true;
    fast.update(input, 0.025f);
    require(std::abs(glm::distance(position(normal), start) - 0.1f) < 1e-5f, "normalized movement");
    require(std::abs(glm::distance(position(fast), start) - 0.3f) < 1e-5f, "speed boost");
    input.fast = false;
    paused.update(input, 20);
    require(std::abs(glm::distance(position(paused), start) - 0.2f) < 1e-5f, "time-step clamp");
    input.movement = {0, 1, 0};
    input.look = {100, -10000};
    normal.update(input, 0.025f);
    auto inverseView = glm::inverse(normal.view());
    require(std::abs(glm::determinant(inverseView) - 1) < 1e-4f, "finite orthonormal camera");
    require(std::abs(-inverseView[2].y - std::sin(glm::radians(89.0f))) < 1e-4f, "pitch limit");
}
}

int main() {
    try {
        checkMeshes();
        checkCamera();
        std::cout << "Mesh winding, indices, transforms, projection and camera checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
