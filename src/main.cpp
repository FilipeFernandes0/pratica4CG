// Include standard headers
#include <stdio.h>
#include <stdlib.h>
#include <vector>

// Include GLEW
#include <GL/glew.h>

// Include GLFW
#include <GLFW/glfw3.h>
GLFWwindow* window;

// GLM header file
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
using namespace glm;

// Os nossos headers
#include "shader.hpp"
#include "Trail.hpp"
#include "Camera.hpp"

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

int larguraJanela = SCR_WIDTH;
int alturaJanela = SCR_HEIGHT;

float deltaTime = 0.0f;
float lastFrame = 0.0f;
Camera camera;

//--------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* janela, int largura, int altura)
{
    if (largura > 0 && altura > 0) {
        larguraJanela = largura;
        alturaJanela = altura;
        glViewport(0, 0, largura, altura);
    }
}

//--------------------------------------------------------------------------------
int main()
{
    // 1. Inicializar GLFW
    if (!glfwInit()) {
        fprintf(stderr, "Falha ao inicializar GLFW\n");
        return -1;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "BikeTrail - CG", NULL, NULL);
    if (window == NULL) {
        fprintf(stderr, "Falha ao abrir a janela GLFW\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // 2. Inicializar GLEW
    glewExperimental = true;
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Falha ao inicializar GLEW\n");
        glfwTerminate();
        return -1;
    }

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwGetFramebufferSize(window, &larguraJanela, &alturaJanela);
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // 3. Carregar shaders da pista
    GLuint trailProgram = LoadShaders("shaders/trail.vert", "shaders/trail.frag");
    GLint mvpLoc = glGetUniformLocation(trailProgram, "uMVP");
    GLint colorLoc = glGetUniformLocation(trailProgram, "uColor");
    GLint sizeLoc = glGetUniformLocation(trailProgram, "pointSize");

    // 4. Criar os pontos de controlo e gerar a spline
    std::vector<Point3D> knots = {
        { -10.0f, 0.0f, -10.0f },
        {   0.0f, 0.0f, -15.0f },
        {  10.0f, 0.0f,  -5.0f },
        {   5.0f, 0.0f,  10.0f }
    };

    NaturalCubicSpline3D spline;
    spline.BuildSpline(knots);

    std::vector<Point3D> curvePoints;
    float maxT = spline.GetMaxT();
    const int samples = 100;
    for (int i = 0; i <= samples; ++i) {
        float t = (static_cast<float>(i) / samples) * maxT;
        curvePoints.push_back(spline.Evaluate(t));
    }

    // 5. Enviar os pontos para a GPU (VAO + VBO)
    GLuint trailVAO, trailVBO;
    glGenVertexArrays(1, &trailVAO);
    glGenBuffers(1, &trailVBO);

    glBindVertexArray(trailVAO);
    glBindBuffer(GL_ARRAY_BUFFER, trailVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 curvePoints.size() * sizeof(Point3D),
                 curvePoints.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point3D), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);



    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // 6. Render loop
    do {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        
        camera.update(spline, deltaTime);
        glm::mat4 View = camera.getViewMatrix();

        glm::mat4 Projection = glm::perspective(
            glm::radians(45.0f),
            static_cast<float>(larguraJanela) / static_cast<float>(alturaJanela),
            0.1f,
            200.0f
        );
        glm::mat4 MVP = Projection * View;



        glUseProgram(trailProgram);
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(MVP));
        glUniform3f(colorLoc, 0.25f, 0.95f, 0.35f); // verde
        glUniform1f(sizeLoc, 1.0f);

        glBindVertexArray(trailVAO);
        glDrawArrays(GL_LINE_STRIP, 0, static_cast<GLsizei>(curvePoints.size()));
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();

    } while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
             glfwWindowShouldClose(window) == 0);

    // 7. Limpeza
    glDeleteBuffers(1, &trailVBO);
    glDeleteVertexArrays(1, &trailVAO);
    glDeleteProgram(trailProgram);

    glfwTerminate();
    return 0;
}