#ifndef HUD_HPP
#define HUD_HPP

#include <GLFW/glfw3.h>

void initHud(GLFWwindow* window);
void drawHud(float speedKmh, float speedRatio, float slopePercent);
void cleanupHud();

#endif
