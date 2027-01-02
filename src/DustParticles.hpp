#ifndef DUST_PARTICLES_HPP
#define DUST_PARTICLES_HPP

#include <GL/glew.h>
#include <glm/glm.hpp>

bool initDust();
void updateDust(const glm::vec3& emitter, const glm::vec3& forward,
                float intensity, float deltaTime);
void drawDust(const glm::mat4& viewProjection, float pointScale);
void cleanupDust();

#endif
