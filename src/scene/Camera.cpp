#include "scene/Camera.hpp"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>

glm::vec3 Camera::forward() const {
    return {std::cos(yaw_) * std::cos(pitch_), std::sin(pitch_), std::sin(yaw_) * std::cos(pitch_)};
}

void Camera::setView(glm::vec3 position, glm::vec3 target) {
    auto d=target-position; auto length=glm::length(d);
    for(int i=0;i<3;++i) if(!std::isfinite(position[i]) || !std::isfinite(target[i])) throw std::invalid_argument("Invalid camera view");
    if(!std::isfinite(length) || length<1e-5f) throw std::invalid_argument("Invalid camera view direction");
    d/=length; position_=position; yaw_=std::atan2(d.z,d.x); pitch_=std::asin(std::clamp(d.y,-.999f,.999f));
}

void Camera::fit(glm::vec3 minimum, glm::vec3 maximum) {
    auto center = (minimum + maximum) * 0.5f;
    auto radius = glm::length(maximum - minimum) * 0.5f;
    if (!std::isfinite(radius) || radius < 0.001f || radius > 30.0f)
        throw std::runtime_error("Asset bounds cannot fit the camera clipping range");
    position_ = center - forward() * (radius / std::sin(glm::radians(20.0f)));
}

void Camera::update(const CameraInput& input, float seconds) {
    const float sensitivity = glm::radians(0.13f);
    yaw_ = std::remainder(yaw_ + sensitivity * input.look.x, glm::radians(360.0f));
    pitch_ = std::clamp(pitch_ - sensitivity * input.look.y, glm::radians(-89.0f), glm::radians(89.0f));
    const glm::vec3 ahead = forward();
    const glm::vec3 up{0, 1, 0};
    const glm::vec3 right = glm::normalize(glm::cross(ahead, up));
    glm::vec3 motion = right * input.movement.x + up * input.movement.y + ahead * input.movement.z;
    float length = glm::length(motion);
    if (length > 0.00001f) {
        float distance = (input.fast ? 12.0f : 4.0f) * std::clamp(seconds, 0.0f, 0.05f);
        if (input.analog) distance *= std::min(length, 1.0f);
        position_ += motion * (distance / length);
    }
}

glm::mat4 Camera::view() const {
    return glm::lookAtRH(position_, position_ + forward(), glm::vec3(0, 1, 0));
}

void Camera::setVerticalFov(float degrees) {
    if (!std::isfinite(degrees) || degrees < 10.f || degrees > 100.f) throw std::invalid_argument("Invalid camera FOV");
    verticalFov_ = degrees;
}

glm::mat4 Camera::projection(float aspect, float verticalFovDegrees) {
    if (!std::isfinite(verticalFovDegrees) || verticalFovDegrees < 10.f || verticalFovDegrees > 100.f) throw std::invalid_argument("Invalid camera FOV");
    glm::mat4 matrix = glm::perspectiveRH_ZO(glm::radians(verticalFovDegrees), aspect, 0.25f, 120.0f);
    matrix[1][1] *= -1.0f;
    return matrix;
}
