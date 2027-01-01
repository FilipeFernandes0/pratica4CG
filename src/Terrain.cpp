


#include "Terrain.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cmath>

Terrain::Terrain()
    : width(0),
      depth(0),
      terrainWidth(0.0f),
      terrainDepth(0.0f),
      minimumAltitude(0.0f),
      maximumAltitude(255.0f),
      altitudeScale(1.0f),
      VAO(0),
      VBO(0),
            EBO(0),
            normalBuffer(0),
            textures{0, 0, 0} {
}

Terrain::~Terrain() {
    releaseMesh();
        releaseTextures();
}

void Terrain::release() {
    releaseMesh();
        releaseTextures();
}

bool Terrain::loadHeightmap(const std::string& path,
                            float requestedTerrainWidth,
                            float requestedTerrainDepth,
                            float requestedMinimumAltitude,
                            float requestedMaximumAltitude,
                            float requestedAltitudeScale) {
    int imageWidth = 0;
    int imageHeight = 0;
    int channels = 0;

    unsigned char* pixels = stbi_load(path.c_str(), &imageWidth, &imageHeight,
                                      &channels, 1);
    if (pixels == nullptr || imageWidth < 2 || imageHeight < 2) {
        return false;
    }

    width = static_cast<unsigned int>(imageWidth);
    depth = static_cast<unsigned int>(imageHeight);
    terrainWidth = requestedTerrainWidth;
    terrainDepth = requestedTerrainDepth;
    minimumAltitude = requestedMinimumAltitude;
    maximumAltitude = requestedMaximumAltitude;
    altitudeScale = requestedAltitudeScale;

    buildMesh(pixels);
    stbi_image_free(pixels);

    setupMesh();
    return true;
}

bool Terrain::loadTextures(const std::string& grassPath,
                           const std::string& soilPath,
                           const std::string& rockPath) {
    releaseTextures();
    const std::string paths[3] = { grassPath, soilPath, rockPath };
    for (unsigned int i = 0; i < 3; ++i) {
        if (!loadTexture(paths[i], textures[i])) {
            releaseTextures();
            return false;
        }
    }
    return true;
}

bool Terrain::calculateNormals(GLuint computeProgram) {
    if (computeProgram == 0 || normalBuffer == 0 || vertices.empty()) {
        return false;
    }

    std::vector<float> heights;
    heights.reserve(vertices.size());
    for (size_t i = 0; i < vertices.size(); ++i) {
        heights.push_back(vertices[i].Position.y);
    }

    GLuint heightTexture = 0;
    glGenTextures(1, &heightTexture);
    glBindTexture(GL_TEXTURE_2D, heightTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, static_cast<GLsizei>(width),
                 static_cast<GLsizei>(depth), 0, GL_RED, GL_FLOAT,
                 heights.data());
    glBindImageTexture(0, heightTexture, 0, GL_FALSE, 0, GL_READ_ONLY,
                       GL_R32F);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, normalBuffer);

    glUseProgram(computeProgram);
    const GLint cellSizeLocation =
        glGetUniformLocation(computeProgram, "uCellSize");
    glUniform2f(cellSizeLocation,
                terrainWidth / static_cast<float>(width - 1),
                terrainDepth / static_cast<float>(depth - 1));
    GLuint timerQuery = 0;
    glGenQueries(1, &timerQuery);
    glBeginQuery(GL_TIME_ELAPSED, timerQuery);
    glDispatchCompute((width + 15) / 16, (depth + 15) / 16, 1);
    glEndQuery(GL_TIME_ELAPSED);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT |
                    GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT |
                    GL_BUFFER_UPDATE_BARRIER_BIT);

    GLuint64 elapsedNanoseconds = 0;
    glGetQueryObjectui64v(timerQuery, GL_QUERY_RESULT, &elapsedNanoseconds);
    glDeleteQueries(1, &timerQuery);
    std::printf("Terrain normals computed on GPU: %u x %u, %llu work-groups, %.3f ms\n",
                width, depth,
                static_cast<unsigned long long>(((width + 15) / 16) *
                                                ((depth + 15) / 16)),
                static_cast<double>(elapsedNanoseconds) / 1000000.0);

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, 0);
    glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_R32F);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &heightTexture);
    glUseProgram(0);
    return true;
}

bool Terrain::validateNormals(float tolerance) const {
    if (normalBuffer == 0 || vertices.empty() || width < 2 || depth < 2) {
        return false;
    }

    const GLsizeiptr bufferSize = static_cast<GLsizeiptr>(
        vertices.size() * sizeof(glm::vec4));
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, normalBuffer);
    const glm::vec4* gpuNormals = static_cast<const glm::vec4*>(
        glMapBufferRange(GL_SHADER_STORAGE_BUFFER, 0, bufferSize,
                         GL_MAP_READ_BIT));
    if (gpuNormals == nullptr) {
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
        return false;
    }

    const float cellSizeX = terrainWidth / static_cast<float>(width - 1);
    const float cellSizeZ = terrainDepth / static_cast<float>(depth - 1);
    float maximumError = 0.0f;
    float maximumLengthError = 0.0f;
    bool valid = true;

    for (unsigned int row = 0; row < depth && valid; ++row) {
        for (unsigned int column = 0; column < width; ++column) {
            const unsigned int leftColumn = column == 0 ? 0 : column - 1;
            const unsigned int rightColumn =
                std::min(column + 1, width - 1);
            const unsigned int upRow = row == 0 ? 0 : row - 1;
            const unsigned int downRow = std::min(row + 1, depth - 1);

            const float heightLeft =
                vertices[row * width + leftColumn].Position.y;
            const float heightRight =
                vertices[row * width + rightColumn].Position.y;
            const float heightUp =
                vertices[upRow * width + column].Position.y;
            const float heightDown =
                vertices[downRow * width + column].Position.y;

            const float slopeX = (heightRight - heightLeft) /
                (static_cast<float>(rightColumn - leftColumn) * cellSizeX);
            const float slopeZ = (heightDown - heightUp) /
                (static_cast<float>(downRow - upRow) * cellSizeZ);
            const glm::vec3 expected = glm::normalize(
                glm::vec3(-slopeX, 1.0f, -slopeZ));
            const glm::vec3 actual = glm::vec3(gpuNormals[row * width + column]);
            const float error = glm::length(actual - expected);
            const float lengthError = std::abs(glm::length(actual) - 1.0f);
            const bool finiteValues =
                std::isfinite(expected.x) && std::isfinite(expected.y) &&
                std::isfinite(expected.z) && std::isfinite(actual.x) &&
                std::isfinite(actual.y) && std::isfinite(actual.z) &&
                std::isfinite(error) && std::isfinite(lengthError);

            maximumError = std::max(maximumError, error);
            maximumLengthError = std::max(maximumLengthError, lengthError);
            if (!finiteValues || error > tolerance ||
                lengthError > tolerance) {
                valid = false;
                break;
            }
        }
    }

    const GLboolean unmapped = glUnmapBuffer(GL_SHADER_STORAGE_BUFFER);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    if (unmapped == GL_FALSE) {
        valid = false;
        std::printf("Terrain normal validation: FAILED, SSBO unmap failed\n");
        return false;
    }
    std::printf("Terrain normal validation: %s, max vector error %.7f, "
                "max length error %.7f\n",
                valid ? "OK" : "FAILED", maximumError, maximumLengthError);
    return valid;
}

void Terrain::buildMesh(const unsigned char* pixels) {
    vertices.clear();
    indices.clear();
    vertices.reserve(static_cast<size_t>(width) * depth);
    indices.reserve(static_cast<size_t>(width - 1) * (depth - 1) * 6);

    for (unsigned int row = 0; row < depth; ++row) {
        for (unsigned int column = 0; column < width; ++column) {
            const unsigned int pixelIndex = row * width + column;
            const float x = (static_cast<float>(column) /
                             static_cast<float>(width - 1) - 0.5f) * terrainWidth;
            const float z = (static_cast<float>(row) /
                             static_cast<float>(depth - 1) - 0.5f) * terrainDepth;

            Vertex vertex;
            vertex.Position = glm::vec3(x, pixelHeight(pixels[pixelIndex]), z);
            vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
            vertex.TexCoords = glm::vec2(
                static_cast<float>(column) / static_cast<float>(width - 1),
                static_cast<float>(row) / static_cast<float>(depth - 1));
            vertices.push_back(vertex);
        }
    }

    for (unsigned int row = 0; row < depth - 1; ++row) {
        for (unsigned int column = 0; column < width - 1; ++column) {
            const unsigned int topLeft = row * width + column;
            const unsigned int topRight = topLeft + 1;
            const unsigned int bottomLeft = (row + 1) * width + column;
            const unsigned int bottomRight = bottomLeft + 1;

            indices.push_back(topLeft);
            indices.push_back(bottomLeft);
            indices.push_back(topRight);

            indices.push_back(topRight);
            indices.push_back(bottomLeft);
            indices.push_back(bottomRight);
        }
    }
}

void Terrain::setupMesh() {
    releaseMesh();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenBuffers(1, &normalBuffer);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                 indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, Position)));
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, normalBuffer);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(glm::vec4)),
                 nullptr, GL_DYNAMIC_COPY);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec4), nullptr);
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, TexCoords)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Terrain::draw() const {
    for (unsigned int i = 0; i < 3; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
    }
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()),
                   GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
}

float Terrain::getHeight(float x, float z) const {
    if (vertices.empty()) {
        return 0.0f;
    }

    const float normalizedX = (x / terrainWidth) + 0.5f;
    const float normalizedZ = (z / terrainDepth) + 0.5f;
    const float clampedX = std::max(0.0f, std::min(1.0f, normalizedX));
    const float clampedZ = std::max(0.0f, std::min(1.0f, normalizedZ));

    const float gridX = clampedX * static_cast<float>(width - 1);
    const float gridZ = clampedZ * static_cast<float>(depth - 1);
    const unsigned int column = std::min(
        static_cast<unsigned int>(gridX), width - 2);
    const unsigned int row = std::min(
        static_cast<unsigned int>(gridZ), depth - 2);
    const float fractionX = gridX - static_cast<float>(column);
    const float fractionZ = gridZ - static_cast<float>(row);

    const float topLeft = vertices[row * width + column].Position.y;
    const float topRight = vertices[row * width + column + 1].Position.y;
    const float bottomLeft = vertices[(row + 1) * width + column].Position.y;
    const float bottomRight =
        vertices[(row + 1) * width + column + 1].Position.y;

    if (fractionX + fractionZ <= 1.0f) {
        return topLeft + fractionX * (topRight - topLeft) +
               fractionZ * (bottomLeft - topLeft);
    }

    return bottomRight + (1.0f - fractionX) * (topRight - bottomRight) +
           (1.0f - fractionZ) * (bottomLeft - bottomRight);
}

float Terrain::getSlope(float x, float z) const {
    const float sample = 0.12f;
    const float dx = (getHeight(x + sample, z) - getHeight(x - sample, z)) /
                     (2.0f * sample);
    const float dz = (getHeight(x, z + sample) - getHeight(x, z - sample)) /
                     (2.0f * sample);
    return std::sqrt(dx * dx + dz * dz) /
           std::sqrt(1.0f + dx * dx + dz * dz);
}

unsigned int Terrain::getWidth() const {
    return width;
}

unsigned int Terrain::getDepth() const {
    return depth;
}

float Terrain::pixelHeight(unsigned char pixel) const {
    const float normalizedPixel = static_cast<float>(pixel) / 255.0f;
    const float altitude = minimumAltitude +
        normalizedPixel * (maximumAltitude - minimumAltitude);
    return (altitude - minimumAltitude) * altitudeScale;
}

void Terrain::releaseMesh() {
    if (EBO != 0) {
        glDeleteBuffers(1, &EBO);
        EBO = 0;
    }
    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }
    if (normalBuffer != 0) {
        glDeleteBuffers(1, &normalBuffer);
        normalBuffer = 0;
    }
    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }
}

void Terrain::releaseTextures() {
    for (unsigned int i = 0; i < 3; ++i) {
        if (textures[i] != 0) {
            glDeleteTextures(1, &textures[i]);
            textures[i] = 0;
        }
    }
}

bool Terrain::loadTexture(const std::string& path, GLuint& texture) {
    int imageWidth = 0;
    int imageHeight = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &imageWidth, &imageHeight,
                                      &channels, 3);
    if (pixels == nullptr || imageWidth < 1 || imageHeight < 1) {
        return false;
    }

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, imageWidth, imageHeight, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}

void Terrain::editHeights(const std::function<float(float, float, float)>& edit) {
    for (Vertex& v : vertices) {
        v.Position.y = edit(v.Position.x, v.Position.z, v.Position.y);
    }
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                    vertices.data());
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
