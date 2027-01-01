#version 400 core

layout (location = 0) in vec3 aPosition;

out vec3 TexCoords;

uniform mat4 uView;
uniform mat4 uProjection;

void main() {
    TexCoords = aPosition;
    vec4 position = uProjection * uView * vec4(aPosition, 1.0);
    gl_Position = position.xyww;
}
