#version 430

layout (location = 0) in vec4 VertexPosition;   // xyz = posicao, w = idade
layout (location = 1) in vec4 VertexVelocity;   // w = tempo de vida

out float Fade;

uniform mat4 MVP;
uniform float uPointScale;   // converte tamanho no mundo em pixeis

void main() {
    float t = VertexVelocity.w > 0.0 ? VertexPosition.w / VertexVelocity.w : 1.0;
    Fade = 1.0 - clamp(t, 0.0, 1.0);          // 0 = morta

    gl_Position = MVP * vec4(VertexPosition.xyz, 1.0);
    float size = mix(0.0025, 0.007, t);        // a nuvem vai abrindo
    gl_PointSize = Fade > 0.0 ? uPointScale * size / gl_Position.w : 0.0;
    if (Fade <= 0.0) {
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);   // fora do ecra
    }
}
