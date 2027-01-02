#version 430 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aInstancePosition;
layout (location = 4) in vec2 aInstanceScaleRotation;

uniform mat4 uViewProjection;

out vec3 Position;
out vec3 Normal;
out vec2 TexCoord;

void main() {
    float scale = aInstanceScaleRotation.x;
    float angle = aInstanceScaleRotation.y;
    float c = cos(angle);
    float s = sin(angle);
    vec3 localPosition = vec3(
        c * aPosition.x - s * aPosition.z,
        aPosition.y,
        s * aPosition.x + c * aPosition.z);
    vec3 localNormal = vec3(
        c * aNormal.x - s * aNormal.z,
        aNormal.y,
        s * aNormal.x + c * aNormal.z);
    Position = aInstancePosition + scale * localPosition;
    Normal = normalize(localNormal);
    TexCoord = aTexCoord;
    gl_Position = uViewProjection * vec4(Position, 1.0);
}
