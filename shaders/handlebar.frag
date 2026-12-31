#version 400 core

in vec3 Position;
in vec3 Normal;
in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform vec3 uLightDirection;   // direcao do sol, em coordenadas da camara

void main() {
    vec3 color = texture(texture_diffuse1, TexCoord).rgb;

    // Modelo de Phong: ambiente + difusa + especular
    vec3 n = normalize(Normal);
    vec3 s = normalize(uLightDirection);
    vec3 v = normalize(-Position);
    float diffuse = max(dot(n, s), 0.0);
    float specular = 0.0;
    if (diffuse > 0.0) {
        specular = pow(max(dot(v, reflect(-s, n)), 0.0), 32.0);
    }

    vec3 ambientTerm = 0.45 * color;
    vec3 diffuseTerm = 0.70 * diffuse * color;
    vec3 specularTerm = 0.12 * specular * vec3(1.0);
    FragColor = vec4(ambientTerm + diffuseTerm + specularTerm, 1.0);
}
