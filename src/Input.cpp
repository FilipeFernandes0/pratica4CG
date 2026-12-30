#include "Input.hpp"

void processInput(GLFWwindow* window, Camera& camera){
    camera.setPedaling(glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS);
    camera.setBrake(glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS);
    camera.setRestart(glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS);
}

