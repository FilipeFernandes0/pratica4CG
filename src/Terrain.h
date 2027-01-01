#include <functional>



#ifndef TERRAIN_H
#define TERRAIN_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "mesh.hpp"

class Terrain {
public:
    Terrain();
    ~Terrain();

    bool loadHeightmap(const std::string& path,
                       float terrainWidth,
                       float terrainDepth,
                       float minimumAltitude,
                       float maximumAltitude,
                       float altitudeScale);
    bool loadTextures(const std::string& grassPath,
                      const std::string& soilPath,
                      const std::string& rockPath);
    bool calculateNormals(GLuint computeProgram);
    bool validateNormals(float tolerance = 0.0001f) const;

    void release();
    void draw() const;
    float getHeight(float x, float z) const;
    float getSlope(float x, float z) const;

    unsigned int getWidth() const;
    unsigned int getDepth() const;

    void editHeights(const std::function<float(float, float, float)>& edit);

private:
    unsigned int width;
    unsigned int depth;
    float terrainWidth;
    float terrainDepth;
    float minimumAltitude;
    float maximumAltitude;
    float altitudeScale;

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    GLuint VAO;
    GLuint VBO;
    GLuint EBO;
    GLuint normalBuffer;
    GLuint textures[3];

    void buildMesh(const unsigned char* pixels);
    void setupMesh();
    void releaseMesh();
    void releaseTextures();
    bool loadTexture(const std::string& path, GLuint& texture);
    float pixelHeight(unsigned char pixel) const;
};

#endif
