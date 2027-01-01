#version 430 core

in float vAltitude;
in vec2 vTexCoords;
in vec3 vNormal;
in vec3 vWorldNormal;
in vec3 vPosition;

uniform float uMaximumHeight;
uniform sampler2D uGrassTexture;
uniform sampler2D uSoilTexture;
uniform sampler2D uRockTexture;
uniform vec3 uLightDirection;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform bool uFogEnabled;

out vec4 FragColor;

void main() {
    float altitude = clamp(vAltitude / uMaximumHeight, 0.0, 1.0);
    vec2 tiledCoords = vTexCoords * 20.0;
    vec3 grass = texture(uGrassTexture, tiledCoords).rgb;
    vec3 soil = texture(uSoilTexture, tiledCoords).rgb;
    vec3 rock = texture(uRockTexture, tiledCoords).rgb;

    // A normal calculada pelo Compute Shader permite distinguir zonas planas
    // de encostas, sem depender apenas da altitude.
    vec3 worldNormal = normalize(vWorldNormal);
    float slope = 1.0 - clamp(abs(worldNormal.y), 0.0, 1.0);

    // Relva: zonas baixas e pouco inclinadas.
    float grassWeight = (1.0 - smoothstep(0.10, 0.36, slope)) *
                        (1.0 - smoothstep(0.28, 0.58, altitude));

    // Rocha: encostas acentuadas ou zonas de maior altitude.
    float rockBySlope = smoothstep(0.20, 0.62, slope);
    float rockByAltitude = smoothstep(0.62, 0.88, altitude);
    float rockWeight = max(rockBySlope, rockByAltitude);

    // A terra ocupa naturalmente a zona intermédia entre os dois materiais.
    float soilWeight = max(0.0, 1.0 - grassWeight - rockWeight);
    float totalWeight = grassWeight + soilWeight + rockWeight;
    grassWeight /= totalWeight;
    soilWeight /= totalWeight;
    rockWeight /= totalWeight;

    vec3 ground = grassWeight * grass + soilWeight * soil + rockWeight * rock;

    vec3 normal = normalize(vNormal);
    vec3 lightDirection = normalize(uLightDirection);
    vec3 viewDirection = normalize(-vPosition);
    float diffuse = max(dot(normal, lightDirection), 0.0);
    vec3 reflectedLight = reflect(-lightDirection, normal);
    float specular = pow(max(dot(viewDirection, reflectedLight), 0.0), 24.0);

    vec3 ambientTerm = 0.30 * ground;
    vec3 diffuseTerm = 0.72 * diffuse * ground;
    vec3 fillTerm = 0.035 * ground;
    vec3 specularTerm = 0.045 * specular * vec3(1.0);
    vec3 litColor = ambientTerm + diffuseTerm + fillTerm + specularTerm;
    float fogFactor = 1.0;
    if (uFogEnabled) {
        float distanceToCamera = length(vPosition);
        fogFactor = clamp((uFogEnd - distanceToCamera) /
                          (uFogEnd - uFogStart), 0.0, 1.0);
    }
    FragColor = vec4(mix(uFogColor, litColor, fogFactor), 1.0);
}
