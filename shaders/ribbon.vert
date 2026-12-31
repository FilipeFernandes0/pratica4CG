#version 430 core

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTexCoord;

out vec3 Normal;
out vec2 TexCoord;
out vec3 Position;

uniform mat4 uMVP;

void main() {
    Position = VertexPosition;
    Normal = VertexNormal;
    TexCoord = VertexTexCoord;
    gl_Position = uMVP * vec4(VertexPosition, 1.0);
}
