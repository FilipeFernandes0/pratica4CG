#version 400 core

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTexCoord;

uniform mat4 uMVP;
uniform mat4 uModel;
uniform mat3 uNormalMatrix;

out vec3 Position;
out vec3 Normal;
out vec2 TexCoord;

void main() {
    Position = vec3(uModel * vec4(VertexPosition, 1.0));
    Normal = normalize(uNormalMatrix * VertexNormal);
    TexCoord = VertexTexCoord;
    gl_Position = uMVP * vec4(VertexPosition, 1.0);
}
