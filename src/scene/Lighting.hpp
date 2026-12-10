#pragma once
#include <glm/glm.hpp>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include "scene/Atmosphere.hpp"
#include "scene/Effects.hpp"

struct LightConfig {
    glm::vec3 direction{-0.5f, 0.85f, 0.45f}; // surface towards light
    glm::vec3 ambient{0.10f, 0.20f, 0.30f};
    glm::vec3 direct{0.60f, 0.40f, 0.20f};
};
inline LightConfig validatedLight(LightConfig light) {
    for (int i=0;i<3;++i) {
        if (!std::isfinite(light.direction[i]) || !std::isfinite(light.ambient[i]) ||
            !std::isfinite(light.direct[i]) || light.ambient[i]<0 || light.direct[i]<0 ||
            light.ambient[i]+light.direct[i]>1)
            throw std::invalid_argument("Invalid directional light or linear RGB terms");
    }
    const double length=std::sqrt(double(light.direction.x)*light.direction.x +
        double(light.direction.y)*light.direction.y + double(light.direction.z)*light.direction.z);
    if (!std::isfinite(length) || length < 1e-8) throw std::invalid_argument("Invalid zero light direction");
    light.direction=glm::vec3(glm::dvec3(light.direction)/length);
    return light;
}
struct alignas(16) FrameUniform {
    glm::mat4 viewProjection{1};
    glm::vec4 lightDirection{};
    glm::vec4 ambient{};
    glm::vec4 direct{};
    glm::mat4 lightViewProjection{1};
    m8a::Tail environment{};
    m8b::Effects effects{};
    glm::vec4 lakeSplash{0,0,10,0}; // Legacy R3 ring.
    glm::vec4 lakeWind{.8f,.6f,.45f,0.f}; // horizontal direction, strength, wrapped wind phase
    std::array<glm::vec4,4> lakeRipples{}; // x, z, age, strength
};
static_assert(alignof(FrameUniform)==16 && sizeof(FrameUniform)==416);
static_assert(offsetof(FrameUniform,lightDirection)==64 && offsetof(FrameUniform,ambient)==80 && offsetof(FrameUniform,direct)==96 && offsetof(FrameUniform,lightViewProjection)==112);
static_assert(offsetof(FrameUniform,environment)==176 && offsetof(FrameUniform,effects)==304);
static_assert(offsetof(FrameUniform,lakeSplash)==320 && offsetof(FrameUniform,lakeWind)==336 && offsetof(FrameUniform,lakeRipples)==352);
inline FrameUniform makeFrameUniform(const glm::mat4& matrix, LightConfig config) {
    auto light=validatedLight(config);
    return {matrix, glm::vec4(light.direction,0), glm::vec4(light.ambient,0), glm::vec4(light.direct,0)};
}
