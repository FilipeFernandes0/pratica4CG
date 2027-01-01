#ifndef SKYBOX_HPP
#define SKYBOX_HPP

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>

class Skybox {
public:
    Skybox();
    ~Skybox();

    bool load(const std::string& directory);
    void draw(GLuint shaderProgram, const glm::mat4& view,
              const glm::mat4& projection) const;

private:
    GLuint VAO;
    GLuint VBO;
    GLuint cubemap;

    bool loadCubemap(const std::string& directory);
    void release();
};

#endif
