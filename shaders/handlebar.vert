#version 400 core

layout (location = 0) in vec3 VertexPosition;
layout (location = 2) in vec2 VertexTexCoord;

out vec2 TexCoord;

uniform mat4 uMVP;

void main() {
    TexCoord = VertexTexCoord;
    gl_Position = uMVP * vec4(VertexPosition, 1.0);
}