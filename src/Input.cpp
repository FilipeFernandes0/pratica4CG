#include "Input.hpp"

void processInput(GLFWwindow* window, Camera& camera){
    camera.setPedaling(glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS);
    camera.setBrake(glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS);
    camera.setRestart(glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS);
}

int selectTrail(GLFWwindow* window, int currentTrail) {
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) return 1;
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) return 2;
    return currentTrail;   // nenhuma tecla: fica a mesma
}
