#include "Vegetation.hpp"

#include <algorithm>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

Vegetation::Vegetation() : pine(nullptr), oak(nullptr), shrub(nullptr) {}

Vegetation::~Vegetation() {
    clear();
}

void Vegetation::clear() {
    delete pine;
    delete oak;
    delete shrub;
    pine = nullptr;
    oak = nullptr;
    shrub = nullptr;
    instances.clear();
}

float Vegetation::noise(int x, int z, int salt) {
    unsigned int value = static_cast<unsigned int>(x * 374761393 +
                                                    z * 668265263 +
                                                    salt * 1442695041);
    value = (value ^ (value >> 13U)) * 1274126177U;
    value ^= value >> 16U;
    return static_cast<float>(value & 0x00ffffffU) / 16777215.0f;
}

bool Vegetation::nearTrail(float x, float z,
                           const NaturalCubicSpline3D& trail) const {
    const float maxT = trail.GetMaxT();
    const float step = 0.12f;
    const float exclusionRadius = 0.95f;
    for (float t = 0.0f; t <= maxT; t += step) {
        const Point3D point = trail.Evaluate(t);
        const float dx = x - point.x;
        const float dz = z - point.z;
        if (dx * dx + dz * dz < exclusionRadius * exclusionRadius) {
            return true;
        }
    }
    return false;
}

bool Vegetation::load(const Terrain& terrain,
                      const NaturalCubicSpline3D& trail) {
    clear();

    pine = new Model("assets/vegetation/optimized/pine_medium_lod1.obj");
    oak = new Model("assets/vegetation/optimized/oak_medium_lod1.obj");
    shrub = new Model("assets/vegetation/optimized/pine_small_lod1.obj");

    const float minCoordinate = -18.5f;
    const float spacing = 2.25f;

    for (int ix = 0; ix < 17; ++ix) {
        for (int iz = 0; iz < 17; ++iz) {
            // A segunda condição cria pequenos grupos em vez de uma grelha uniforme.
            if (noise(ix, iz, 0) < 0.35f ||
                noise(ix / 2, iz / 2, 6) < 0.28f) {
                continue;
            }

            const float jitterX = (noise(ix, iz, 1) - 0.5f) * 1.2f;
            const float jitterZ = (noise(ix, iz, 2) - 0.5f) * 1.2f;
            const float x = minCoordinate + ix * spacing + jitterX;
            const float z = minCoordinate + iz * spacing + jitterZ;
            const float height = terrain.getHeight(x, z);
            const float slope = terrain.getSlope(x, z);

            if (nearTrail(x, z, trail) || slope > 0.52f || height > 3.45f) {
                continue;
            }

            Model* selected = shrub;
            const float type = noise(ix, iz, 3);
            if (type > 0.48f) {
                selected = oak;
            }
            if (type > 0.76f) {
                selected = pine;
            }

            float scale = 0.72f + 0.42f * noise(ix, iz, 4);
            if (selected == pine) {
                scale = 0.78f + 0.28f * noise(ix, iz, 4);
            } else if (selected == oak) {
                scale = 0.82f + 0.28f * noise(ix, iz, 4);
            } else {
                scale = 0.55f + 0.20f * noise(ix, iz, 4);
            }
            const float rotation = noise(ix, iz, 5) * 6.2831853f;
            glm::mat4 transform(1.0f);
            transform = glm::translate(transform, glm::vec3(x, height, z));
            transform = glm::rotate(transform, rotation, glm::vec3(0.0f, 1.0f, 0.0f));
            transform = glm::scale(transform, glm::vec3(scale));
            instances.push_back({selected, transform});
        }
    }
    return !instances.empty();
}

void Vegetation::draw(GLuint shaderProgram, const glm::mat4& viewProjection,
                      const glm::vec3& lightDirection,
                      const FogSettings& fog,
                      const glm::vec3& cameraPosition) const {
    glUseProgram(shaderProgram);
    applyFogParameters(shaderProgram, fog);
    applyFogCameraPosition(shaderProgram, cameraPosition);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const GLint mvpLocation = glGetUniformLocation(shaderProgram, "uMVP");
    const GLint modelLocation = glGetUniformLocation(shaderProgram, "uModel");
    const GLint normalLocation = glGetUniformLocation(shaderProgram, "uNormalMatrix");
    const GLint lightLocation = glGetUniformLocation(shaderProgram, "uLightDirection");
    glUniform3fv(lightLocation, 1, glm::value_ptr(lightDirection));

    for (const Instance& instance : instances) {
        const glm::mat4 mvp = viewProjection * instance.transform;
        const glm::mat3 normalMatrix = glm::transpose(glm::inverse(
            glm::mat3(instance.transform)));
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE,
                           glm::value_ptr(instance.transform));
        glUniformMatrix3fv(normalLocation, 1, GL_FALSE,
                           glm::value_ptr(normalMatrix));
        instance.model->Draw(shaderProgram);
    }
    glDisable(GL_BLEND);
}
