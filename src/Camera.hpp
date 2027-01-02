#ifndef CAMERA_HPP
#define CAMERA_HPP

#include <glm/glm.hpp>
#include "Trail.hpp"

class Camera {
private:
    float t = 0.0f;
    float speed = 0.0f;
    bool pedaling = false;
    bool brake = false;
    bool restart = false;
    float height = 0.05f;
    float steerAngle = 0.0f;
    float leanAngle = 0.0f;
    float bounce = 0.0f;
    float bounceSpeed = 0.0f;
    float previousGrade = 0.0f;
    float bobPhase = 0.0f;
    float bobAmount = 0.0f;
    float currentSlope = 0.0f;



    glm::vec3 camPosition = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 camTarget   = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);

public:
    void update(const NaturalCubicSpline3D& trail, float deltaTime);
    glm::mat4 getViewMatrix() const;
    void setPedaling(bool value){pedaling = value;
    }
    void setBrake(bool value){brake = value;
    }
    void setRestart(bool value){restart = value;
    }

    float getSteerAngle() const { return steerAngle; }
    float getLeanAngle() const { return leanAngle; }
    float getBounce() const { return bounce; }
    float getT() const { return t; }
    float getSpeed() const { return speed; }
    bool isBraking() const { return brake; }
    float getSlope() const { return currentSlope; }


};

#endif