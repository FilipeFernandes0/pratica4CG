#ifndef INPUT_HPP
#define INPUT_HPP

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "Camera.hpp"

void processInput(GLFWwindow* window, Camera& camera);
int selectTrail(GLFWwindow* window, int currentTrail);

#endif