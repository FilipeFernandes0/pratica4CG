#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>

void Camera::update(const NaturalCubicSpline3D& trail, float deltaTime){
    float maxT = trail.GetMaxT();
    if(maxT < 0.0){
        return;
    }
    const float slopeDistance = 0.2f;
    const float verticalExaggeration = 2.5f;
    Point3D here = trail.Evaluate(t);
    Point3D ahead = trail.Evaluate(glm::min(t + slopeDistance, maxT));
    float horizontal = glm::length(glm::vec2(ahead.x - here.x, ahead.z - here.z));
    float slope = 0.0f;

    if(horizontal > 0.001f){
        slope = (ahead.y - here.y)/horizontal/verticalExaggeration;
    }

    slope = glm::clamp(slope,-0.10f, 0.10f);


    const float pedalAcceleration = 0.10f;
    const float brakeForce = 0.25f;
    const float friction = 0.02f;
    const float airDrag = 0.25f;
    const float gravity = 0.8f;
    const float maxSpeed = 0.45f;
    const float minPedalSpeed = 0.06f;
    

    float acceleration = -friction - airDrag * speed - gravity * slope;

    if(pedaling){
        acceleration += pedalAcceleration;

    }

    if(brake){
        acceleration -= brakeForce;
    }

  



    speed = glm::clamp(speed + acceleration * deltaTime, 0.0f, maxSpeed);

    if(pedaling && !brake && speed < minPedalSpeed){
        speed = minPedalSpeed;
    }

     t += speed * deltaTime;

      if(restart){
        t = 0.0f;
        speed = 0.0f;
    }




    if(t >= maxT - 0.2f){
        t = 0.0f;
    }
     Point3D p = trail.Evaluate(t);
     glm::vec3 pos(p.x,p.y,p.z);

    float lookAhead = 0.2f;
    float targetT = t + lookAhead;
    if (targetT > maxT) {
        targetT = maxT;
    }

    Point3D target = trail.Evaluate(targetT);

    camPosition = pos + cameraUp * height;
    const float tiltDegrees = 10.0f;   
    camTarget = glm::vec3(target.x,
                          target.y + height - lookAhead * std::tan(glm::radians(tiltDegrees)),
                          target.z);


}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(camPosition, camTarget, cameraUp);
}
