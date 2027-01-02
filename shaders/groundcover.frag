#version 430 core

in vec3 Position;
in vec3 Normal;
in vec2 TexCoord;

uniform vec3 uLightDirection;
uniform sampler2D uGroundCoverTexture;
uniform vec3 uFogCameraPosition;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform bool uFogEnabled;

out vec4 FragColor;

void main() {
    vec4 albedo = texture(uGroundCoverTexture, TexCoord);
    // Mantém as extremidades suaves da textura sem deixar halos opacos.
    if (albedo.a < 0.25) {
        discard;
    }

    vec3 n = normalize(Normal);
    if (!gl_FrontFacing) {
        n = -n;
    }
    vec3 light = normalize(uLightDirection);
    float diffuse = max(dot(n, light), 0.0);
    // A componente ambiente evita que as faces inclinadas fiquem quase
    // pretas, mantendo a variação causada pela luz solar.
    vec3 litColor = albedo.rgb * (0.46 + 0.62 * diffuse);

    float fogFactor = 1.0;
    if (uFogEnabled) {
        float distanceToCamera = length(Position - uFogCameraPosition);
        fogFactor = clamp((uFogEnd - distanceToCamera) /
                          (uFogEnd - uFogStart), 0.0, 1.0);
    }
    FragColor = vec4(mix(uFogColor, litColor, fogFactor), 1.0);
}
