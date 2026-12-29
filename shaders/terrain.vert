#version 430 core

layout (location = 0) in vec3 aPos;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out float vAltitude;

void main() {
    vAltitude = aPos.y;
    gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);
}
