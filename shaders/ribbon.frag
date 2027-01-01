#version 430 core

in vec3 Normal;
in vec2 TexCoord;
in vec3 Position;
uniform vec3 uCameraPosition;
out vec4 FragColor;

uniform sampler2D uTrail;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform bool uFogEnabled;

void main() {
    // Terra escura, com dois sulcos onde passam as rodas
    vec3 ground = texture(uTrail, TexCoord).rgb * vec3(0.95, 0.82, 0.68);
    float ruts = smoothstep(0.09, 0.02, abs(abs(TexCoord.x - 0.5) - 0.17));
    ground *= 1.0 - 0.30 * ruts;

    // Mesma luz do sol que o terreno
    vec3 sun = normalize(vec3(-0.45, 0.82, 0.35));
    vec3 n = normalize(Normal);
    float diffuse = max(dot(n, sun), 0.0);

    // Especular (Phong): pouca, porque a terra e baca
    vec3 v = normalize(uCameraPosition - Position);
    float specular = 0.0;
    if (diffuse > 0.0) {
        specular = pow(max(dot(v, reflect(-sun, n)), 0.0), 24.0);
    }

    float alpha = smoothstep(0.0, 0.10, TexCoord.x) * smoothstep(1.0, 0.90, TexCoord.x);
    vec3 litColor = ground * (0.30 + 0.80 * diffuse) +
                    0.08 * specular * vec3(1.0);
    float fogFactor = 1.0;
    if (uFogEnabled) {
        float distanceToCamera = length(uCameraPosition - Position);
        fogFactor = clamp((uFogEnd - distanceToCamera) /
                          (uFogEnd - uFogStart), 0.0, 1.0);
    }
    FragColor = vec4(mix(uFogColor, litColor, fogFactor), alpha);
    
}
