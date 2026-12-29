#version 430 core

in float vAltitude;

uniform float uMaximumHeight;

out vec4 FragColor;

void main() {
    float factor = clamp(vAltitude / uMaximumHeight, 0.0, 1.0);
    vec3 lowColor = vec3(0.10, 0.24, 0.08);
    vec3 highColor = vec3(0.72, 0.68, 0.34);
    FragColor = vec4(mix(lowColor, highColor, factor), 1.0);
}
