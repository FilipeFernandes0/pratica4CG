#ifndef BIKE_MODEL_HPP
#define BIKE_MODEL_HPP

#include <GL/glew.h>
#include <glm/glm.hpp>

void loadBikeModel();
void drawBikeModel(GLuint program, const glm::mat4& projection,
                   const glm::vec3& lightDirection,
                   float lean, float steer, float bounce);
glm::vec3 bikeWheelPosition(float lean, float steer, float bounce);
void releaseBikeModel();

#endif
