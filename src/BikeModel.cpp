#include "BikeModel.hpp"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <common/model.hpp>

static Model* frame = nullptr;     // quadro: nao vira
static Model* steering = nullptr;  // guiador, maos, forqueta e roda
static Model* leftArm = nullptr;
static Model* rightArm = nullptr;

// Pontos medidos no modelo
static const glm::vec3 axisPoint(0.0f, 0.45f, -0.42f);   // eixo da direcao
static const glm::vec3 axisTilt(0.0f, 1.0f, 0.39f);      // inclinado para tras
static const glm::vec3 leftWrist(-0.59f, 0.44f, -0.22f);
static const glm::vec3 rightWrist(0.58f, 0.44f, -0.22f);
static const glm::vec3 leftShoulder(-0.54f, 0.27f, 0.69f);
static const glm::vec3 rightShoulder(0.53f, 0.27f, 0.70f);

// Onde a bicicleta fica em frente a camara (inclina toda nas curvas)
static glm::mat4 bikeMatrix(float lean, float bounce) {
    glm::mat4 m = glm::rotate(glm::mat4(1.0f), lean, glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::translate(m, glm::vec3(0.0f, -0.70f + bounce, -1.30f));
}

// Rotacao em torno do eixo da direcao
static glm::mat4 steerMatrix(float steer) {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), axisPoint);
    m = glm::rotate(m, steer, glm::normalize(axisTilt));
    return glm::translate(m, -axisPoint);
}

// O ombro fica parado; o braco aponta para o novo pulso e estica o necessario
static glm::mat4 armMatrix(const glm::vec3& shoulder, const glm::vec3& wrist,
                           const glm::mat4& steer) {
    const glm::vec3 target = glm::vec3(steer * glm::vec4(wrist, 1.0f));
    const glm::vec3 before = wrist - shoulder;
    const glm::vec3 after = target - shoulder;
    const glm::vec3 direction = glm::normalize(before);

    // 1. Esticar ou encolher ao longo do braco
    const float k = glm::length(after) / glm::length(before);
    glm::mat3 stretch(1.0f);
    for (int column = 0; column < 3; ++column) {
        stretch[column] += (k - 1.0f) * direction * direction[column];
    }

    // 2. Rodar ate apontar para o pulso
    glm::mat4 rotation(1.0f);
    const glm::vec3 axis = glm::cross(direction, glm::normalize(after));
    if (glm::length(axis) > 0.0001f) {
        rotation = glm::rotate(rotation, std::asin(glm::length(axis)),
                               glm::normalize(axis));
    }

    glm::mat4 m = glm::translate(glm::mat4(1.0f), shoulder);
    m = m * rotation * glm::mat4(stretch);
    return glm::translate(m, -shoulder);
}

static void drawPart(GLuint program, Model* part, const glm::mat4& projection,
                     const glm::mat4& modelView) {
    const glm::mat4 mvp = projection * modelView;
    const glm::mat3 normalMatrix =
        glm::transpose(glm::inverse(glm::mat3(modelView)));
    glUniformMatrix4fv(glGetUniformLocation(program, "uMVP"),
                       1, GL_FALSE, glm::value_ptr(mvp));
    glUniformMatrix4fv(glGetUniformLocation(program, "uModelView"),
                       1, GL_FALSE, glm::value_ptr(modelView));
    glUniformMatrix3fv(glGetUniformLocation(program, "uNormalMatrix"),
                       1, GL_FALSE, glm::value_ptr(normalMatrix));
    part->Draw(program);
}

void loadBikeModel() {
    frame = new Model("assets/model/bike_frame.obj");
    steering = new Model("assets/model/bike_steer.obj");
    leftArm = new Model("assets/model/arm_left.obj");
    rightArm = new Model("assets/model/arm_right.obj");
}

void drawBikeModel(GLuint program, const glm::mat4& projection,
                   const glm::vec3& lightDirection,
                   float lean, float steer, float bounce) {
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);
    glUniform3fv(glGetUniformLocation(program, "uLightDirection"),
                 1, glm::value_ptr(lightDirection));

    const glm::mat4 bike = bikeMatrix(lean, bounce);
    const glm::mat4 turn = steerMatrix(steer);

    drawPart(program, frame, projection, bike);
    drawPart(program, steering, projection, bike * turn);
    drawPart(program, leftArm, projection,
             bike * armMatrix(leftShoulder, leftWrist, turn));
    drawPart(program, rightArm, projection,
             bike * armMatrix(rightShoulder, rightWrist, turn));
}

glm::vec3 bikeWheelPosition(float lean, float steer, float bounce) {
    const glm::vec4 wheel(0.0f, -0.28f, -0.74f, 1.0f);
    return glm::vec3(bikeMatrix(lean, bounce) * steerMatrix(steer) * wheel);
}

void releaseBikeModel() {
    delete frame;
    delete steering;
    delete leftArm;
    delete rightArm;
    frame = steering = leftArm = rightArm = nullptr;
}
