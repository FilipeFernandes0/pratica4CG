#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>

void Camera::update(const NaturalCubicSpline3D& trail, float deltaTime){
    float maxT = trail.GetMaxT();
    if(maxT < 0.0){
        return;
    }

    t += speed * deltaTime;
    if(t >= maxT){
        t = 0.0f;
    }
     Point3D p = trail.Evaluate(t);
     glm::vec3 pos(p.x,p.y,p.z);

    float lookAhead = 1.0f;
    float targetT = t + lookAhead;
    if (targetT > maxT) {
        targetT = maxT;
    }

    Point3D target = trail.Evaluate(targetT);

    camPosition = pos + cameraUp * height;
    camTarget = glm::vec3(target.x, target.y, target.z);


}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(camPosition, camTarget, cameraUp);
}
