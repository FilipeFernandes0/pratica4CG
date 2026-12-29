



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

    void release();
    void draw() const;
    float getHeight(float x, float z) const;

    unsigned int getWidth() const;
    unsigned int getDepth() const;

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

    void buildMesh(const unsigned char* pixels);
    void setupMesh();
    void releaseMesh();
    float pixelHeight(unsigned char pixel) const;
};

#endif
