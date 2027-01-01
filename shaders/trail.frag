#version 400 core
    out vec4 FragColor;
    uniform vec3 uColor;
    uniform vec3 uFogCameraPosition;
    uniform vec3 uFogColor;
    uniform float uFogStart;
    uniform float uFogEnd;
    uniform bool uFogEnabled;
    in vec3 vPosition;
    void main() {
        float fogFactor = 1.0;
        if (uFogEnabled) {
            float distanceToCamera = length(vPosition - uFogCameraPosition);
            fogFactor = clamp((uFogEnd - distanceToCamera) /
                              (uFogEnd - uFogStart), 0.0, 1.0);
        }
        FragColor = vec4(mix(uFogColor, uColor, fogFactor), 1.0);
    }
