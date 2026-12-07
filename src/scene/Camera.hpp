#pragma once

#include <glm/glm.hpp>

struct CameraInput {
    glm::vec2 look{};
    // Right, world up, forward.
    glm::vec3 movement{};
    bool fast{};
    bool analog{};
};

class Camera {
public:
    void setView(glm::vec3 position, glm::vec3 target);
    void fit(glm::vec3 minimum, glm::vec3 maximum);
    void update(const CameraInput& input, float seconds);
    glm::mat4 view() const;
    glm::vec3 position() const { return position_; }
    static glm::mat4 projection(float aspect);

private:
    glm::vec3 forward() const;
    glm::vec3 position_{5.2f, 4.0f, 9.0f};
    float yaw_{glm::radians(-120.0f)};
    float pitch_{glm::radians(-17.5f)};
};
