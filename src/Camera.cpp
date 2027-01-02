#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>

void Camera::update(const NaturalCubicSpline3D& trail, float deltaTime){
    float maxT = trail.GetMaxT();
    if(maxT < 0.0){
        return;
    }
    const float slopeDistance = 0.2f;
    const float verticalExaggeration = 2.0f;
    Point3D here = trail.Evaluate(t);
    Point3D ahead = trail.Evaluate(glm::min(t + slopeDistance, maxT));
    float horizontal = glm::length(glm::vec2(ahead.x - here.x, ahead.z - here.z));
    float slope = 0.0f;

    if(horizontal > 0.001f){
        slope = (ahead.y - here.y)/horizontal/verticalExaggeration;
    }

    currentSlope = slope;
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

    Point3D n = trail.Evaluate(glm::min(t + 0.1f, maxT));
    Point3D a = trail.Evaluate(glm::min(t + 0.25f, maxT));
    Point3D b = trail.Evaluate(glm::min(t + 0.35f, maxT));
    glm::vec2 now(n.x - p.x, n.z - p.z);
    glm::vec2 next(b.x - a.x, b.z - a.z);

    float curve = std::atan2(now.y * next.x - now.x * next.y, glm::dot(now, next));

    const float steerGain = 0.3f;
    const float maxSteer = glm::radians(15.0f);
    float wantedSteer = glm::clamp(curve * steerGain, -maxSteer, maxSteer);
    float wantedLean = wantedSteer * 0.5f * (speed / maxSpeed);
    float smoothing = glm::min(4.0f * deltaTime, 1.0f);
    steerAngle += (wantedSteer - steerAngle) * smoothing;
    leanAngle += (wantedLean - leanAngle) * smoothing;

    Point3D g = trail.Evaluate(glm::min(t + 0.02f, maxT));
    float step = glm::length(glm::vec2(g.x - p.x, g.z - p.z));
    float grade = previousGrade;
    if (step > 0.001f) {
        grade = (g.y - p.y) / step;
    }
    float kick = glm::clamp(grade - previousGrade, -1.0f, 1.0f);
    previousGrade = grade;

    const float bumpStrength = 0.8f;
    const float stiffness = 150.0f;
    const float damping = 10.0f;
    const float maxBounce = 0.05f;

    float dt = glm::min(deltaTime, 1.0f / 30.0f);
    bounceSpeed -= kick * speed * bumpStrength;
    bounceSpeed += (-stiffness * bounce - damping * bounceSpeed) * dt;
    bounce = glm::clamp(bounce + bounceSpeed * dt, -maxBounce, maxBounce);

    camPosition = pos + cameraUp * height;
    const float tiltDegrees = 10.0f;   
    camTarget = glm::vec3(target.x,
                          target.y + height - lookAhead * std::tan(glm::radians(tiltDegrees)),
                          target.z);

    const float bobAmplitude = 0.002f;
    float wantedBob = (pedaling && !brake) ? 1.0f : 0.0f;
    bobAmount += (wantedBob - bobAmount) * glm::min(4.0f * deltaTime, 1.0f);

    float frequency = 1.0f + speed / maxSpeed;
    bobPhase += frequency * 6.2832f * deltaTime;

    float bob = std::sin(bobPhase) * bobAmplitude * bobAmount;
    camPosition.y += bob;
    camTarget.y += bob;


}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(camPosition, camTarget, cameraUp);
}
