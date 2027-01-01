#ifndef FOG_HPP
#define FOG_HPP

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cstdio>

struct FogSettings {
    glm::vec3 color;
    float startDistance;
    float endDistance;
    bool enabled;
};

inline void applyFogParameters(GLuint program, const FogSettings& fog) {
    glUseProgram(program);
    const GLint colorLocation = glGetUniformLocation(program, "uFogColor");
    const GLint startLocation = glGetUniformLocation(program, "uFogStart");
    const GLint endLocation = glGetUniformLocation(program, "uFogEnd");
    const GLint enabledLocation = glGetUniformLocation(program, "uFogEnabled");
    if (colorLocation < 0 || startLocation < 0 || endLocation < 0 ||
        enabledLocation < 0) {
        std::fprintf(stderr, "Falha ao localizar uniforms do nevoeiro\n");
        return;
    }
    glUniform3fv(colorLocation, 1,
                 glm::value_ptr(fog.color));
    glUniform1f(startLocation, fog.startDistance);
    glUniform1f(endLocation, fog.endDistance);
    glUniform1i(enabledLocation,
                fog.enabled ? 1 : 0);
}

inline void applyFogCameraPosition(GLuint program,
                                   const glm::vec3& cameraPosition) {
    const GLint location = glGetUniformLocation(program, "uFogCameraPosition");
    if (location < 0) {
        std::fprintf(stderr, "Falha ao localizar uFogCameraPosition\n");
        return;
    }
    glUniform3fv(location, 1,
                 glm::value_ptr(cameraPosition));
}

#endif
