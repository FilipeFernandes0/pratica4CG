#version 400 core

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTexCoord;

out vec3 Position;      // em coordenadas da camara
out vec3 Normal;        // em coordenadas da camara
out vec2 TexCoord;

uniform mat4 uModelView;
uniform mat3 uNormalMatrix;
uniform mat4 uMVP;

void main() {
    Position = vec3(uModelView * vec4(VertexPosition, 1.0));
    Normal = normalize(uNormalMatrix * VertexNormal);
    TexCoord = VertexTexCoord;
    gl_Position = uMVP * vec4(VertexPosition, 1.0);
}
