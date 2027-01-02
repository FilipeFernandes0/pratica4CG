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
GLuint VertexArrayID;
GLuint programID;

// Os nossos headers
#include "shader.hpp"
#include "Trail.hpp"
#include "Camera.hpp"
#include "Terrain.h"
#include "Knots.hpp"
#include "Input.hpp"
#include "TrailRibbon.hpp"
#include "Vegetation.hpp"
#include "GroundCover.hpp"
#include "Skybox.hpp"
#include "Fog.hpp"
#include <common/model.hpp>


const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

int larguraJanela = SCR_WIDTH;
int alturaJanela = SCR_HEIGHT;

float deltaTime = 0.0f;
float lastFrame = 0.0f;
Camera camera;
Model* bikeHandsModel;

// Parâmetros do terreno e da adaptação da pista.
const float TERRAIN_MIN_ALTITUDE = 375.0f;
const float TERRAIN_MAX_ALTITUDE = 1993.0f;
const float TERRAIN_MAX_HEIGHT = 4.0f;
const float TRAIL_TERRAIN_MARGIN = 0.02f;
const FogSettings DEFAULT_FOG = {
    glm::vec3(0.72f, 0.80f, 0.85f),
    5.0f,
    28.0f,
    true
};

//--------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* janela, int largura, int altura)
{
    if (largura > 0 && altura > 0) {
        larguraJanela = largura;
        alturaJanela = altura;
        glViewport(0, 0, largura, altura);
    }
}

void transferDataToGPUMemory(void)
{
   glGenVertexArrays(1, &VertexArrayID);
    glBindVertexArray(VertexArrayID);
    
    programID = LoadShaders( 
        "shaders/handlebar.vert", 
        "shaders/handlebar.frag" 
    );

    bikeHandsModel = new Model("assets/model/model.obj");
   


}

void drawBikeHands(const glm::vec3& lightDirection){
     GLuint MatrixID = glGetUniformLocation(programID, "uMVP");

    glClear(GL_DEPTH_BUFFER_BIT);

    glm::mat4 handlebarProjection = glm::perspective(
        glm::radians(65.0f),
        static_cast<float>(larguraJanela) / static_cast<float>(alturaJanela),
        0.01f, 10.0f);
        // Centro da direcao, em torno do qual o guiador roda
    const glm::vec3 steerPivot(0.0f, 0.0f, -0.45f);

    // Le-se de baixo para cima: virar, colocar a frente da camara, inclinar
    glm::mat4 handlebarModel = glm::mat4(1.0f);

    handlebarModel = glm::rotate(handlebarModel, camera.getLeanAngle(), glm::vec3(0.0f, 0.0f, 1.0f));
    handlebarModel = glm::translate(handlebarModel, steerPivot);
    handlebarModel = glm::rotate(handlebarModel, camera.getSteerAngle(), glm::vec3(0.0f, 1.0f, 0.0f));
    handlebarModel = glm::translate(handlebarModel, -steerPivot);
    handlebarModel = glm::translate(handlebarModel, glm::vec3(0.0f, -0.70f + camera.getBounce(), -1.30f));
    glm::mat4 handlebarMVP = handlebarProjection * handlebarModel;

    glUseProgram(programID);
    glUniformMatrix4fv(MatrixID, 1, GL_FALSE, glm::value_ptr(handlebarMVP));
    const glm::mat3 normalMatrix =
        glm::transpose(glm::inverse(glm::mat3(handlebarModel)));
    glUniformMatrix4fv(glGetUniformLocation(programID, "uModelView"),
                       1, GL_FALSE, glm::value_ptr(handlebarModel));
    glUniformMatrix3fv(glGetUniformLocation(programID, "uNormalMatrix"),
                       1, GL_FALSE, glm::value_ptr(normalMatrix));
    glUniform3fv(glGetUniformLocation(programID, "uLightDirection"),
                 1, glm::value_ptr(lightDirection));
    bikeHandsModel->Draw(programID);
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
    // OpenGL 4.3 is required by the terrain normal compute shader.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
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
    transferDataToGPUMemory();

    Skybox skybox;
    GLuint skyboxProgram = LoadShaders("shaders/skybox.vert",
                                       "shaders/skybox.frag");
    if (skyboxProgram == 0 || !skybox.load("assets/skybox")) {
        fprintf(stderr, "Falha ao carregar a skybox\n");
        glDeleteProgram(skyboxProgram);
        glDeleteProgram(programID);
        glfwTerminate();
        return -1;
    }
    glUseProgram(skyboxProgram);
    glUniform1i(glGetUniformLocation(skyboxProgram, "uSkybox"), 0);

    // 3. Carregar shaders do terreno
    GLuint terrainProgram = LoadShaders("shaders/terrain.vert", "shaders/terrain.frag");
    GLint terrainModelLoc = glGetUniformLocation(terrainProgram, "uModel");
    GLint terrainViewLoc = glGetUniformLocation(terrainProgram, "uView");
    GLint terrainProjectionLoc = glGetUniformLocation(terrainProgram, "uProjection");
    GLint terrainMaximumHeightLoc = glGetUniformLocation(terrainProgram, "uMaximumHeight");
    GLint terrainGrassTextureLoc = glGetUniformLocation(terrainProgram, "uGrassTexture");
    GLint terrainSoilTextureLoc = glGetUniformLocation(terrainProgram, "uSoilTexture");
    GLint terrainRockTextureLoc = glGetUniformLocation(terrainProgram, "uRockTexture");
    GLint terrainLightDirectionLoc = glGetUniformLocation(terrainProgram, "uLightDirection");

    GLuint terrainComputeProgram = LoadComputeShader("shaders/terrain.comp");
    if (terrainComputeProgram == 0) {
        fprintf(stderr, "Falha ao carregar o Compute Shader do terreno\n");
        glDeleteProgram(terrainProgram);
        glfwTerminate();
        return -1;
    }

    Terrain terrain;
    const float terrainAltitudeScale = TERRAIN_MAX_HEIGHT /
        (TERRAIN_MAX_ALTITUDE - TERRAIN_MIN_ALTITUDE);
    if (!terrain.loadHeightmap("assets/processed/heightmap_covilha_257.png",
                               40.0f, 40.0f, TERRAIN_MIN_ALTITUDE,
                               TERRAIN_MAX_ALTITUDE,
                               terrainAltitudeScale)) {
        fprintf(stderr, "Falha ao carregar o heightmap do terreno\n");
        glDeleteProgram(terrainComputeProgram);
        glDeleteProgram(terrainProgram);
        glfwTerminate();
        return -1;
    }
    flattenTerrainUnderTrail(GetKnots(), terrain);
    if (!terrain.calculateNormals(terrainComputeProgram)) {
        fprintf(stderr, "Falha ao calcular as normais do terreno na GPU\n");
        glDeleteProgram(terrainComputeProgram);
        glDeleteProgram(terrainProgram);
        terrain.release();
        glfwTerminate();
        return -1;
    }
    if (!terrain.validateNormals()) {
        fprintf(stderr, "Falha na validacao das normais calculadas na GPU\n");
        glDeleteProgram(terrainProgram);
        terrain.release();
        glfwTerminate();
        return -1;
    }
    glDeleteProgram(terrainComputeProgram);
    if (!terrain.loadTextures("assets/textures/grass.jpg",
                              "assets/textures/dirt.jpg",
                              "assets/textures/rock.jpg")) {
        fprintf(stderr, "Falha ao carregar as texturas do terreno\n");
        glDeleteProgram(terrainProgram);
        terrain.release();
        glfwTerminate();
        return -1;
    }
    glUseProgram(terrainProgram);
    glUniform1i(terrainGrassTextureLoc, 0);
    glUniform1i(terrainSoilTextureLoc, 1);
    glUniform1i(terrainRockTextureLoc, 2);

    // 4. Carregar shaders da pista
    GLuint trailProgram = LoadShaders("shaders/trail.vert", "shaders/trail.frag");
    GLint mvpLoc = glGetUniformLocation(trailProgram, "uMVP");
    GLint colorLoc = glGetUniformLocation(trailProgram, "uColor");
    GLint sizeLoc = glGetUniformLocation(trailProgram, "pointSize");

        // GR33 Grande Rota do Zezere: Penhas da Saude ate ao limite sul do mapa.
        std::vector<Point3D> knots = GetKnots();

    NaturalCubicSpline3D originalSpline;
    originalSpline.BuildSpline(knots);

    // A trajectória horizontal da spline original é amostrada densamente.
    // Apenas a coordenada Y é substituída pela altura do terreno.
    std::vector<Point3D> curvePoints;
    const float originalMaxT = originalSpline.GetMaxT();
    const int samples = 2000;
    for (int i = 0; i <= samples; ++i) {
        const float t = (static_cast<float>(i) / samples) * originalMaxT;
        Point3D point = originalSpline.Evaluate(t);
        point.y = terrain.getHeight(point.x, point.z) + TRAIL_TERRAIN_MARGIN;
        curvePoints.push_back(point);
    }

     const int smoothRadius = 20;
    std::vector<Point3D> original = curvePoints;
    const int count = static_cast<int>(curvePoints.size());

    for (int i = 0; i < count; ++i) {
        float sum = 0.0f;
        int used = 0;
        for (int j = i - smoothRadius; j <= i + smoothRadius; ++j) {
            if (j >= 0 && j < count) {
                sum += original[j].y;
                ++used;
            }
        }
        curvePoints[i].y = sum / used;
    }

    // Esta spline serve para a navegação e para a câmara, mantendo os
    // pontos horizontais da trajectória original e as novas altitudes.
    NaturalCubicSpline3D terrainSpline;
    terrainSpline.BuildSpline(curvePoints);
    initTrailRibbon(terrainSpline, terrain);
    Vegetation vegetation;
    if (!vegetation.load(terrain, terrainSpline)) {
        fprintf(stderr, "Falha ao criar a vegetacao do terreno\n");
    }
    GLuint vegetationProgram = LoadShaders("shaders/vegetation.vert",
                                           "shaders/vegetation.frag");
    GLuint groundCoverProgram = LoadShaders("shaders/groundcover.vert",
                                            "shaders/groundcover.frag");
    GroundCover groundCover;
    const bool groundCoverLoaded =
        groundCoverProgram != 0 && groundCover.load(terrain, terrainSpline);
    if (!groundCoverLoaded) {
        fprintf(stderr, "Falha ao carregar a vegetacao rasteira\n");
    }
    // 6. Enviar os pontos para a GPU (VAO + VBO)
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

    // Controlos temporários de validação visual.
    bool panoramicView = false;
    bool wireframeView = false;
    bool f1WasPressed = false;
    bool f2WasPressed = false;
    bool f3WasPressed = false;
    FogSettings fog = DEFAULT_FOG;

    // Azul-claro para distinguir o terreno do fundo.
    glClearColor(0.35f, 0.65f, 0.90f, 1.0f);

    // 7. Render loop
    do {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        const bool f1Pressed = glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS;
        const bool f2Pressed = glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS;
        const bool f3Pressed = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
        if (f1Pressed && !f1WasPressed) {
            panoramicView = !panoramicView;
        }
        if (f2Pressed && !f2WasPressed) {
            wireframeView = !wireframeView;
        }
        if (f3Pressed && !f3WasPressed) {
            fog.enabled = !fog.enabled;
            std::printf("Nevoeiro %s (F3): start=%.1f end=%.1f\n",
                        fog.enabled ? "ativo" : "inativo",
                        fog.startDistance, fog.endDistance);
        }
        f1WasPressed = f1Pressed;
        f2WasPressed = f2Pressed;
        f3WasPressed = f3Pressed;

        glPolygonMode(GL_FRONT_AND_BACK,
                      wireframeView ? GL_LINE : GL_FILL);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // A câmara original continua a ser actualizada, mas a vista usada
        // pode ser temporariamente substituída pela vista panorâmica.
        processInput(window,camera);
        camera.update(terrainSpline, deltaTime);
        glm::mat4 View;
        if (panoramicView) {
            const glm::vec3 panoramicPosition(0.0f, 55.0f, 20.0f);
            const glm::vec3 terrainCenter(0.0f, 0.0f, 0.0f);
            View = glm::lookAt(panoramicPosition, terrainCenter,
                               glm::vec3(0.0f, 1.0f, 0.0f));
        } else {
            View = camera.getViewMatrix();
        }

        glm::mat4 Projection = glm::perspective(
            glm::radians(65.0f),
            static_cast<float>(larguraJanela) / static_cast<float>(alturaJanela),
            panoramicView ? 0.1f : 0.005f,
            200.0f
        );
        glm::mat4 Model = glm::mat4(1.0f);
        const glm::vec3 sunDirection =
            glm::normalize(glm::vec3(-0.45f, 0.82f, 0.35f));
        const glm::vec3 viewLightDirection =
            glm::normalize(glm::mat3(View) * sunDirection);
        const glm::vec3 cameraPosition = glm::vec3(glm::inverse(View)[3]);

        skybox.draw(skyboxProgram, View, Projection);

        glUseProgram(terrainProgram);
        glUniformMatrix4fv(terrainModelLoc, 1, GL_FALSE, glm::value_ptr(Model));
        glUniformMatrix4fv(terrainViewLoc, 1, GL_FALSE, glm::value_ptr(View));
        glUniformMatrix4fv(terrainProjectionLoc, 1, GL_FALSE,
                           glm::value_ptr(Projection));
        glUniform1f(terrainMaximumHeightLoc, TERRAIN_MAX_HEIGHT);
        glUniform3fv(terrainLightDirectionLoc, 1,
                 glm::value_ptr(viewLightDirection));
        applyFogParameters(terrainProgram, fog);
        terrain.draw();

        glm::mat4 MVP = Projection * View;

        if (groundCoverLoaded) {
            groundCover.draw(groundCoverProgram, vegetationProgram, MVP,
                             sunDirection, fog, cameraPosition);
        }
        vegetation.draw(vegetationProgram, MVP, sunDirection, fog,
                        cameraPosition);

        if (panoramicView) {
            glUseProgram(trailProgram);
            applyFogParameters(trailProgram, fog);
            applyFogCameraPosition(trailProgram, cameraPosition);
            glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(MVP));
            glUniform3f(colorLoc, 0.25f, 0.95f, 0.35f); 
            glUniform1f(sizeLoc, 1.0f);

            glBindVertexArray(trailVAO);
            glDrawArrays(GL_LINE_STRIP, 0, static_cast<GLsizei>(curvePoints.size()));
            glBindVertexArray(0);
        } else {
            drawTrailRibbon(MVP, cameraPosition, fog);
        }

        if (!panoramicView) {
            drawBikeHands(viewLightDirection);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

    } while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
             glfwWindowShouldClose(window) == 0);

    // 8. Limpeza
    glDeleteVertexArrays(1, &VertexArrayID);
    glDeleteProgram(programID);
    glDeleteBuffers(1, &trailVBO);
    glDeleteVertexArrays(1, &trailVAO);
    glDeleteProgram(trailProgram);
    terrain.release();
    glDeleteProgram(terrainProgram);
    glDeleteProgram(skyboxProgram);
    groundCover.release();
    glDeleteProgram(groundCoverProgram);
    glDeleteProgram(vegetationProgram);
    cleanupTrailRibbon();
    delete bikeHandsModel;
    glfwTerminate();
    return 0;
}
