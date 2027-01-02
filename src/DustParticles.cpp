#include "DustParticles.hpp"
#include <vector>
#include <glm/gtc/type_ptr.hpp>
#include "shader.hpp"

static const GLuint totalParticles = 8000;   

static GLuint computeProgram = 0, renderProgram = 0;
static GLuint posBuf = 0, velBuf = 0, particlesVao = 0;

bool initDust() {
    computeProgram = LoadComputeShader("shaders/dust.comp");
    renderProgram = LoadShaders("shaders/dust.vert", "shaders/dust.frag");
    if (computeProgram == 0 || renderProgram == 0) {
        return false;
    }

    
    const std::vector<GLfloat> zeros(totalParticles * 4, 0.0f);
    const GLsizeiptr bufSize = zeros.size() * sizeof(GLfloat);

    glGenBuffers(1, &posBuf);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, posBuf);
    glBufferData(GL_SHADER_STORAGE_BUFFER, bufSize, zeros.data(), GL_DYNAMIC_DRAW);

    glGenBuffers(1, &velBuf);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, velBuf);
    glBufferData(GL_SHADER_STORAGE_BUFFER, bufSize, zeros.data(), GL_DYNAMIC_COPY);

  
    glGenVertexArrays(1, &particlesVao);
    glBindVertexArray(particlesVao);
    glBindBuffer(GL_ARRAY_BUFFER, posBuf);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, velBuf);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    return true;
}

void updateDust(const glm::vec3& emitter, const glm::vec3& forward,
                float intensity, float deltaTime) {
    static float time = 0.0f;
    const float dt = glm::min(deltaTime, 1.0f / 30.0f);
    time += dt;

    glUseProgram(computeProgram);
    glUniform3fv(glGetUniformLocation(computeProgram, "uEmitter"), 1, glm::value_ptr(emitter));
    glUniform3fv(glGetUniformLocation(computeProgram, "uForward"), 1, glm::value_ptr(forward));
    glUniform1f(glGetUniformLocation(computeProgram, "uIntensity"), intensity);
    glUniform1f(glGetUniformLocation(computeProgram, "uDeltaT"), dt);
    glUniform1f(glGetUniformLocation(computeProgram, "uTime"), glm::mod(time, 100.0f));

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, posBuf);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, velBuf);
    glDispatchCompute(totalParticles / 1000, 1, 1);

    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);
}

void drawDust(const glm::mat4& viewProjection, float pointScale) {
    glUseProgram(renderProgram);
    glUniformMatrix4fv(glGetUniformLocation(renderProgram, "MVP"), 1, GL_FALSE,
                       glm::value_ptr(viewProjection));
    glUniform1f(glGetUniformLocation(renderProgram, "uPointScale"), pointScale);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);          // transparentes nao escondem nada

    glBindVertexArray(particlesVao);
    glDrawArrays(GL_POINTS, 0, totalParticles);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_PROGRAM_POINT_SIZE);
}

void cleanupDust() {
    glDeleteBuffers(1, &posBuf);
    glDeleteBuffers(1, &velBuf);
    glDeleteVertexArrays(1, &particlesVao);
    glDeleteProgram(computeProgram);
    glDeleteProgram(renderProgram);
}
