#version 430 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out float vAltitude;
out vec2 vTexCoords;
out vec3 vNormal;
out vec3 vWorldNormal;
out vec3 vPosition;

void main() {
    mat4 modelView = uView * uModel;
    vec4 eyePosition = modelView * vec4(aPos, 1.0);
    vAltitude = aPos.y;
    vTexCoords = aTexCoords;
    vWorldNormal = normalize(transpose(inverse(mat3(uModel))) * aNormal);
    vNormal = normalize(transpose(inverse(mat3(modelView))) * aNormal);
    vPosition = eyePosition.xyz;
    gl_Position = uProjection * eyePosition;
}
