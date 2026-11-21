#version 410

in vec2 TexCoords;
uniform sampler2D AccumTex;
uniform sampler2D RevealTex;
out vec4 FragColor;


void main() {
    float reveal = texture(RevealTex, TexCoords).r;
    if (reveal >= 0.9999) discard; // no glass at this pixel

    vec4 accum = texture(AccumTex, TexCoords);
    vec3 avg = accum.rgb / max(accum.a, 1e-5);
    FragColor = vec4(avg, 1.0 - reveal);
}