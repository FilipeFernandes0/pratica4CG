#include "GroundCover.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {
const char* GRASS_PATH =
    "assets/vegetation/groundcover/grass_medium_1.obj";
const char* HOSTA_PATH =
    "assets/vegetation/groundcover/hosta.obj";
const char* GROUND_COVER_DIRECTORY =
    "assets/vegetation/groundcover";
}

GroundCover::GroundCover()
    : bush(nullptr), bushOrigin(0.0f), grassTexture(0) {}

GroundCover::~GroundCover() {
    release();
}

void GroundCover::releaseGrass() {
    for (GrassPatch& patch : grassPatches) {
        if (patch.instanceVBO != 0) glDeleteBuffers(1, &patch.instanceVBO);
        if (patch.EBO != 0) glDeleteBuffers(1, &patch.EBO);
        if (patch.VBO != 0) glDeleteBuffers(1, &patch.VBO);
        if (patch.VAO != 0) glDeleteVertexArrays(1, &patch.VAO);
    }
    grassPatches.clear();
    if (grassTexture != 0) {
        glDeleteTextures(1, &grassTexture);
        grassTexture = 0;
    }
}

void GroundCover::release() {
    releaseGrass();
    delete bush;
    bush = nullptr;
    bushOrigin = glm::vec3(0.0f);
    bushInstances.clear();
}

float GroundCover::noise(int x, int z, int salt) {
    unsigned int value = static_cast<unsigned int>(x * 374761393 +
                                                    z * 668265263 +
                                                    salt * 1442695041);
    value = (value ^ (value >> 13U)) * 1274126177U;
    value ^= value >> 16U;
    return static_cast<float>(value & 0x00ffffffU) / 16777215.0f;
}

float GroundCover::distanceToTrail(float x, float z,
                                   const NaturalCubicSpline3D& trail) const {
    const float maxT = trail.GetMaxT();
    const float step = 0.18f;
    float closest = 1000.0f;
    for (float t = 0.0f; t <= maxT; t += step) {
        const Point3D point = trail.Evaluate(t);
        const float dx = x - point.x;
        const float dz = z - point.z;
        closest = std::min(closest, std::sqrt(dx * dx + dz * dz));
    }
    return closest;
}

bool GroundCover::createGrassPatch(GrassPatch& patch, const aiMesh* mesh) {
    if (mesh == nullptr || mesh->mNumVertices == 0 || mesh->mNumFaces == 0) {
        return false;
    }

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(mesh->mNumVertices);
    patch.minimumLocalY = 0.0f;
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
        Vertex vertex;
        vertex.Position = glm::vec3(mesh->mVertices[i].x,
                                    mesh->mVertices[i].y,
                                    mesh->mVertices[i].z);
        patch.minimumLocalY = i == 0
            ? vertex.Position.y
            : std::min(patch.minimumLocalY, vertex.Position.y);
        vertex.Normal = mesh->HasNormals()
            ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y,
                        mesh->mNormals[i].z)
            : glm::vec3(0.0f, 1.0f, 0.0f);
        vertex.TexCoords = mesh->mTextureCoords[0]
            ? glm::vec2(mesh->mTextureCoords[0][i].x,
                        mesh->mTextureCoords[0][i].y)
            : glm::vec2(0.0f);
        vertices.push_back(vertex);
    }
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
        const aiFace& face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; ++j) {
            indices.push_back(face.mIndices[j]);
        }
    }

    patch.indexCount = static_cast<GLsizei>(indices.size());
    glGenVertexArrays(1, &patch.VAO);
    glGenBuffers(1, &patch.VBO);
    glGenBuffers(1, &patch.EBO);
    glGenBuffers(1, &patch.instanceVBO);

    glBindVertexArray(patch.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, patch.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, patch.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, Position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, Normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, TexCoords)));

    glBindBuffer(GL_ARRAY_BUFFER, patch.instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, 1, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                          reinterpret_cast<void*>(offsetof(InstanceData, position)));
    glVertexAttribDivisor(3, 1);
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                          reinterpret_cast<void*>(offsetof(InstanceData, scaleRotation)));
    glVertexAttribDivisor(4, 1);
    glBindVertexArray(0);
    return true;
}

bool GroundCover::loadGrass() {
    const char* grassPaths[] = {
        GRASS_PATH,
        "assets/vegetation/groundcover/grass_medium_2.obj",
        "assets/vegetation/groundcover/grass_small_2.obj"
    };
    for (const char* path : grassPaths) {
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(
            path, aiProcess_Triangulate | aiProcess_GenSmoothNormals);
        if (scene == nullptr || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
            scene->mNumMeshes != 1) {
            std::fprintf(stderr, "Falha ao carregar a erva OBJ %s: %s\n",
                         path, importer.GetErrorString());
            return false;
        }
        grassPatches.emplace_back();
        if (!createGrassPatch(grassPatches.back(), scene->mMeshes[0])) {
            return false;
        }
    }

    grassTexture = TextureFromFile("GrassAtlas_baseColor.png",
                                   GROUND_COVER_DIRECTORY);
    return grassTexture != 0;
}

bool GroundCover::loadBush() {
    bush = new Model(HOSTA_PATH);
    if (bush != nullptr) {
        const glm::vec3 minimum = bush->getBoundsMinimum();
        const glm::vec3 maximum = bush->getBoundsMaximum();
        bushOrigin = glm::vec3((minimum.x + maximum.x) * 0.5f,
                               minimum.y,
                               (minimum.z + maximum.z) * 0.5f);
    }
    return bush != nullptr;
}

void GroundCover::uploadGrassInstances(GrassPatch& patch) {
    glBindBuffer(GL_ARRAY_BUFFER, patch.instanceVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 patch.instances.size() * sizeof(InstanceData),
                 patch.instances.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void GroundCover::distribute(const Terrain& terrain,
                             const NaturalCubicSpline3D& trail) {
    const float minCoordinate = -19.0f;
    const float gridStep = 0.62f;
    // O terreno achatado sob a pista chega a aproximadamente 0,62 unidades.
    // A margem adicional evita que os tufos ocupem essa zona, sem usar a
    // margem maior reservada às árvores.
    const float grassTrailClearance = 0.66f;
    const unsigned int maxGrassInstances = 800;
    unsigned int grassCount = 0;

    for (int ix = 0; ix < 62 && grassCount < maxGrassInstances; ++ix) {
        for (int iz = 0; iz < 62 && grassCount < maxGrassInstances; ++iz) {
            const float jitterX = (noise(ix, iz, 10) - 0.5f) * 0.36f;
            const float jitterZ = (noise(ix, iz, 11) - 0.5f) * 0.36f;
            const float x = minCoordinate + ix * gridStep + jitterX;
            const float z = minCoordinate + iz * gridStep + jitterZ;
            const float trailDistance = distanceToTrail(x, z, trail);
            const float height = terrain.getHeight(x, z);
            const float slope = terrain.getSlope(x, z);

            if (trailDistance < grassTrailClearance || slope > 0.46f ||
                height > 3.55f) {
                continue;
            }
            const float probability = trailDistance < 1.8f ? 0.68f : 0.18f;
            if (noise(ix, iz, 12) > probability) {
                continue;
            }

            // Uma célula de ruído maior cria pequenos agrupamentos da mesma
            // variante, em vez de alternar a erva a cada posição da grelha.
            const unsigned int clusterX = static_cast<unsigned int>(ix / 3);
            const unsigned int clusterZ = static_cast<unsigned int>(iz / 3);
            const unsigned int variant = std::min(
                static_cast<unsigned int>(noise(clusterX, clusterZ, 13) * 3.0f),
                2U);
            InstanceData instance;
            // Os OBJ têm cerca de 0,20--0,23 unidades de altura. Esta escala
            // produz tufos visíveis, mas ainda proporcionais à bicicleta.
            const float scale = 0.85f + 0.45f * noise(ix, iz, 14);
            instance.position = glm::vec3(
                x, height - grassPatches[variant].minimumLocalY * scale +
                0.005f, z);
            instance.scaleRotation = glm::vec2(
                scale,
                noise(ix, iz, 15) * 6.2831853f);
            grassPatches[variant].instances.push_back(instance);
            ++grassCount;
        }
    }

    const float bushStep = 2.8f;
    const unsigned int maxBushInstances = 32;
    for (int ix = 0; ix < 14 && bushInstances.size() < maxBushInstances; ++ix) {
        for (int iz = 0; iz < 14 && bushInstances.size() < maxBushInstances; ++iz) {
            const float x = -18.0f + ix * bushStep +
                            (noise(ix, iz, 20) - 0.5f) * 0.9f;
            const float z = -18.0f + iz * bushStep +
                            (noise(ix, iz, 21) - 0.5f) * 0.9f;
            const float trailDistance = distanceToTrail(x, z, trail);
            const float height = terrain.getHeight(x, z);
            if (trailDistance < 0.58f || terrain.getSlope(x, z) > 0.42f ||
                height > 3.35f || noise(ix, iz, 22) > 0.26f) {
                continue;
            }
            glm::mat4 transform(1.0f);
            transform = glm::translate(transform,
                                       glm::vec3(x, height + 0.006f, z));
            transform = glm::rotate(transform, noise(ix, iz, 23) * 6.2831853f,
                                    glm::vec3(0.0f, 1.0f, 0.0f));
            const float scale = 0.34f + 0.16f * noise(ix, iz, 24);
            transform = glm::scale(transform, glm::vec3(scale));
            transform = glm::translate(transform, -bushOrigin);
            bushInstances.push_back(transform);
        }
    }

    for (GrassPatch& patch : grassPatches) {
        uploadGrassInstances(patch);
    }
}

bool GroundCover::load(const Terrain& terrain,
                       const NaturalCubicSpline3D& trail) {
    release();
    if (!loadGrass() || !loadBush()) {
        release();
        return false;
    }
    distribute(terrain, trail);
    std::printf("Ground cover: %u grass instances, %u bush instances, "
                "%u instanced grass draws + %u bush draws\n",
                getGrassInstanceCount(), getBushInstanceCount(),
                static_cast<unsigned int>(grassPatches.size()),
                getBushInstanceCount());
    std::printf("Grass variants: medium1=%zu, medium2=%zu, small2=%zu\n",
                grassPatches[0].instances.size(),
                grassPatches[1].instances.size(),
                grassPatches[2].instances.size());
    return true;
}

void GroundCover::draw(GLuint grassProgram, GLuint bushProgram,
                       const glm::mat4& viewProjection,
                       const glm::vec3& lightDirection,
                       const FogSettings& fog,
                       const glm::vec3& cameraPosition) const {
    glUseProgram(grassProgram);
    applyFogParameters(grassProgram, fog);
    applyFogCameraPosition(grassProgram, cameraPosition);
    glUniformMatrix4fv(glGetUniformLocation(grassProgram, "uViewProjection"),
                       1, GL_FALSE, glm::value_ptr(viewProjection));
    glUniform3fv(glGetUniformLocation(grassProgram, "uLightDirection"), 1,
                 glm::value_ptr(lightDirection));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, grassTexture);
    glDisable(GL_CULL_FACE);
    for (const GrassPatch& patch : grassPatches) {
        if (patch.instances.empty()) continue;
        glBindVertexArray(patch.VAO);
        glDrawElementsInstanced(GL_TRIANGLES, patch.indexCount,
                                GL_UNSIGNED_INT, nullptr,
                                static_cast<GLsizei>(patch.instances.size()));
    }
    glBindVertexArray(0);

    glUseProgram(bushProgram);
    applyFogParameters(bushProgram, fog);
    applyFogCameraPosition(bushProgram, cameraPosition);
    glUniform3fv(glGetUniformLocation(bushProgram, "uLightDirection"), 1,
                 glm::value_ptr(lightDirection));
    const GLint mvpLocation = glGetUniformLocation(bushProgram, "uMVP");
    const GLint modelLocation = glGetUniformLocation(bushProgram, "uModel");
    const GLint normalLocation = glGetUniformLocation(bushProgram, "uNormalMatrix");
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (const glm::mat4& transform : bushInstances) {
        const glm::mat4 mvp = viewProjection * transform;
        const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(transform)));
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(transform));
        glUniformMatrix3fv(normalLocation, 1, GL_FALSE, glm::value_ptr(normalMatrix));
        bush->Draw(bushProgram);
    }
    glDisable(GL_BLEND);
}

unsigned int GroundCover::getGrassInstanceCount() const {
    unsigned int count = 0;
    for (const GrassPatch& patch : grassPatches) {
        count += static_cast<unsigned int>(patch.instances.size());
    }
    return count;
}

unsigned int GroundCover::getBushInstanceCount() const {
    return static_cast<unsigned int>(bushInstances.size());
}

unsigned int GroundCover::getDrawCallCount() const {
    unsigned int calls = 0;
    for (const GrassPatch& patch : grassPatches) {
        if (!patch.instances.empty()) ++calls;
    }
    return calls + getBushInstanceCount();
}
