#include "scene/Scene.hpp"

#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <stdexcept>

namespace {
void quad(MeshData& mesh, glm::vec3 origin, glm::vec3 u, glm::vec3 v, glm::vec3 colour) {
    auto first = static_cast<uint32_t>(mesh.vertices.size());
    glm::vec3 normal = glm::normalize(glm::cross(u, v));
    for (auto p : {origin, origin + u, origin + u + v, origin + v})
        mesh.vertices.push_back({p, normal, colour});
    for (uint32_t i : {0, 1, 2, 0, 2, 3}) mesh.indices.push_back(first + i);
}

MeshData plane() {
    MeshData mesh;
    for (int z = -6; z < 6; ++z) {
        for (int x = -8; x < 8; ++x) {
            const float value = ((x + z) % 2 == 0) ? 0.78f : 0.92f;
            quad(mesh, {x, 0, z + 1}, {1, 0, 0}, {0, 0, -1}, glm::vec3(value));
        }
    }
    return mesh;
}

MeshData cube() {
    MeshData mesh;
    for (int axis = 0; axis < 3; ++axis) {
        for (float sign : {-1.0f, 1.0f}) {
            glm::vec3 n(0), u(0), v(0);
            n[axis] = sign;
            u[(axis + 1) % 3] = sign;
            v[(axis + 2) % 3] = 1;
            quad(mesh, 0.5f * (n - u - v), u, v, glm::vec3(1));
        }
    }
    return mesh;
}

MeshData sphere() {
    constexpr uint32_t rings = 24, slices = 48;
    MeshData mesh;
    auto vertex = [&](glm::vec3 p) { mesh.vertices.push_back({p, p, glm::vec3(1)}); };
    vertex({0, 1, 0});
    for (uint32_t row = 1; row < rings; ++row) {
        float lat = glm::pi<float>() * row / rings;
        for (uint32_t col = 0; col < slices; ++col) {
            float lon = glm::two_pi<float>() * col / slices;
            vertex({std::sin(lat) * std::cos(lon), std::cos(lat), std::sin(lat) * std::sin(lon)});
        }
    }
    auto bottom = static_cast<uint32_t>(mesh.vertices.size());
    vertex({0, -1, 0});
    for (uint32_t col = 0; col < slices; ++col) {
        uint32_t a = 1 + col, b = 1 + (col + 1) % slices;
        mesh.indices.insert(mesh.indices.end(), {0, b, a});
        for (uint32_t row = 1; row + 1 < rings; ++row) {
            mesh.indices.insert(mesh.indices.end(), {a, b, a+slices, b, b+slices, a+slices});
            a += slices;
            b += slices;
        }
        mesh.indices.insert(mesh.indices.end(), {a, b, bottom});
    }
    return mesh;
}

DrawItem item(Shape shape, glm::vec3 position, float degrees, glm::vec3 scale, glm::vec3 tint) {
    auto model = glm::translate(glm::mat4(1), position);
    model = glm::rotate(model, glm::radians(degrees), {0, 1, 0});
    return {static_cast<uint32_t>(shape), {glm::scale(model, scale), glm::vec4(tint, 1)}};
}
}

MeshData makeMesh(Shape shape) {
    switch (shape) {
    case Shape::Plane: return plane();
    case Shape::Cube: return cube();
    case Shape::Sphere: return sphere();
    default: throw std::invalid_argument("Unknown mesh shape");
    }
}

void validateMesh(const MeshData& mesh) {
    if (mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size() % 3 != 0)
        throw std::invalid_argument("Expected indexed triangles");
    for (size_t i=0; i<mesh.vertices.size(); ++i) {
        const auto n=mesh.vertices[i].normal;
        const double n2=double(n.x)*n.x + double(n.y)*n.y + double(n.z)*n.z;
        if (!std::isfinite(n2) || n2 <= 1e-16 || n2 > 1e12)
            throw std::invalid_argument("Invalid vertex normal at index " + std::to_string(i));
    }
    for (auto index : mesh.indices)
        if (index >= mesh.vertices.size()) throw std::out_of_range("Mesh index exceeds vertex count");
}

std::vector<DrawItem> makeScene() {
    return {
        item(Shape::Plane, {0, 0, 0}, 0, {1, 1, 1}, {0.23f, 0.31f, 0.33f}),
        item(Shape::Cube, {-2.8f, 1.15f, -0.6f}, 18, {1.65f, 2.3f, 1.65f}, {0.09f, 0.47f, 0.51f}),
        item(Shape::Cube, {0, 1.55f, -1.5f}, -12, {2.0f, 3.1f, 1.65f}, {0.78f, 0.27f, 0.19f}),
        item(Shape::Cube, {2.85f, 0.7f, -0.7f}, 32, {1.4f, 1.4f, 1.4f}, {0.26f, 0.33f, 0.70f}),
        item(Shape::Sphere, {0.65f, 1.15f, 1.15f}, 0, glm::vec3(1.15f), {0.94f, 0.55f, 0.15f}),
    };
}
