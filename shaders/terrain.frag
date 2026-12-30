#version 430 core

in float vAltitude;
in vec2 vTexCoords;
in vec3 vNormal;
in vec3 vPosition;

uniform float uMaximumHeight;
uniform sampler2D uGrassTexture;
uniform sampler2D uSoilTexture;
uniform sampler2D uRockTexture;
uniform vec3 uLightDirection;

out vec4 FragColor;

void main() {
    float altitude = clamp(vAltitude / uMaximumHeight, 0.0, 1.0);
    vec2 tiledCoords = vTexCoords * 20.0;
    vec3 grass = texture(uGrassTexture, tiledCoords).rgb;
    vec3 soil = texture(uSoilTexture, tiledCoords).rgb;
    vec3 rock = texture(uRockTexture, tiledCoords).rgb;

    vec3 ground = mix(grass, soil, smoothstep(0.28, 0.48, altitude));
    ground = mix(ground, rock, smoothstep(0.62, 0.82, altitude));

    vec3 normal = normalize(vNormal);
    vec3 lightDirection = normalize(uLightDirection);
    vec3 viewDirection = normalize(-vPosition);
    float diffuse = max(dot(normal, lightDirection), 0.0);
    vec3 reflectedLight = reflect(-lightDirection, normal);
    float specular = pow(max(dot(viewDirection, reflectedLight), 0.0), 24.0);

    vec3 ambientTerm = 0.22 * ground;
    vec3 diffuseTerm = 0.78 * diffuse * ground;
    vec3 specularTerm = 0.08 * specular * vec3(1.0);
    FragColor = vec4(ambientTerm + diffuseTerm + specularTerm, 1.0);
}
