#ifndef GROUND_COVER_HPP
#define GROUND_COVER_HPP

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

#include "Fog.hpp"
#include "Terrain.h"
#include "Trail.hpp"
#include "../common/model.hpp"

class GroundCover {
public:
    GroundCover();
    ~GroundCover();

    bool load(const Terrain& terrain, const NaturalCubicSpline3D& trail);
    void draw(GLuint grassProgram, GLuint bushProgram,
              const glm::mat4& viewProjection,
              const glm::vec3& lightDirection,
              const FogSettings& fog,
              const glm::vec3& cameraPosition) const;
    void release();

    unsigned int getGrassInstanceCount() const;
    unsigned int getBushInstanceCount() const;
    unsigned int getDrawCallCount() const;

private:
    struct InstanceData {
        glm::vec3 position;
        glm::vec2 scaleRotation;
    };

    struct GrassPatch {
        GLuint VAO = 0;
        GLuint VBO = 0;
        GLuint EBO = 0;
        GLuint instanceVBO = 0;
        GLsizei indexCount = 0;
        float minimumLocalY = 0.0f;
        std::vector<InstanceData> instances;
    };

    std::vector<GrassPatch> grassPatches;
    Model* bush;
    glm::vec3 bushOrigin;
    std::vector<glm::mat4> bushInstances;
    GLuint grassTexture;

    static float noise(int x, int z, int salt);
    float distanceToTrail(float x, float z,
                          const NaturalCubicSpline3D& trail) const;
    bool loadGrass();
    bool loadBush();
    bool createGrassPatch(GrassPatch& patch, const aiMesh* mesh);
    void uploadGrassInstances(GrassPatch& patch);
    void distribute(const Terrain& terrain,
                    const NaturalCubicSpline3D& trail);
    void releaseGrass();
};

#endif
