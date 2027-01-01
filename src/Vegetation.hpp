#ifndef VEGETATION_HPP
#define VEGETATION_HPP

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "Camera.hpp"
#include "Terrain.h"
#include "Fog.hpp"
#include "../common/model.hpp"

class Vegetation {
public:
    Vegetation();
    ~Vegetation();

    bool load(const Terrain& terrain, const NaturalCubicSpline3D& trail);
    void draw(GLuint shaderProgram, const glm::mat4& viewProjection,
              const glm::vec3& lightDirection,
              const FogSettings& fog,
              const glm::vec3& cameraPosition) const;

private:
    struct Instance {
        Model* model;
        glm::mat4 transform;
    };

    Model* pine;
    Model* oak;
    Model* shrub;
    std::vector<Instance> instances;

    void clear();
    bool nearTrail(float x, float z, const NaturalCubicSpline3D& trail) const;
    static float noise(int x, int z, int salt);
};

#endif
