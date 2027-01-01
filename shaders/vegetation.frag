#version 400 core

in vec3 Position;
in vec3 Normal;
in vec2 TexCoord;

uniform vec3 objectColor;
uniform vec3 uLightDirection;
uniform sampler2D texture_diffuse1;
uniform bool uUseDiffuseTexture;

out vec4 FragColor;

void main() {
    vec4 albedo = vec4(objectColor, 1.0);
    if (uUseDiffuseTexture) {
        albedo *= texture(texture_diffuse1, TexCoord);
        if (albedo.a < 0.35) {
            discard;
        }
    }
    vec3 n = normalize(Normal);
    vec3 light = normalize(uLightDirection);
    float diffuse = max(dot(n, light), 0.0);
    vec3 viewDirection = normalize(-Position);
    vec3 reflected = reflect(-light, n);
    float specular = pow(max(dot(viewDirection, reflected), 0.0), 24.0);

    vec3 ambient = 0.34 * albedo.rgb;
    vec3 sun = 0.68 * diffuse * albedo.rgb;
    vec3 highlight = 0.035 * specular * vec3(1.0);
    FragColor = vec4(ambient + sun + highlight, albedo.a);
}
