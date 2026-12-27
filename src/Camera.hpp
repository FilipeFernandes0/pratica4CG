#ifndef CAMERA_HPP
#define CAMERA_HPP

#include <glm/glm.hpp>
#include "Trail.hpp"

class Camera {
private:
    float t = 0.0f;
    float speed = 5.0f;
    float height = 2.0f;

    glm::vec3 camPosition = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 camTarget   = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);

public:
    void update(const NaturalCubicSpline3D& trail, float deltaTime);
    glm::mat4 getViewMatrix() const;
};

#endif