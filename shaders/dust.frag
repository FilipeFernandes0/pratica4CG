#version 430

in float Fade;

layout( location = 0 ) out vec4 FragColor;

void main() {
    // ponto redondo e suave
    float d = length(gl_PointCoord - vec2(0.5)) * 2.0;
    float alpha = (1.0 - smoothstep(0.3, 1.0, d)) * Fade * 0.35;
    if (alpha <= 0.0) discard;
    FragColor = vec4(0.72, 0.58, 0.42, alpha);
}
