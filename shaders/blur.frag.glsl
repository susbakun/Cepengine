#version 410

in vec2 TexCoords;

uniform sampler2D RenderTex;
uniform vec2 Direction; // (1, 0) = horizontal blur, (0, 1) = vertical blur
uniform float Weight[10];
uniform float Spread = 1.0;


out vec4 FragColor;


void main() {
    vec2 texSize = 1.0 / vec2(textureSize(RenderTex, 0));

    vec4 sum = texture(RenderTex, TexCoords) * Weight[0];
    for (int i = 1; i < 10; i++) {
        vec2 offset = Direction * texSize * float(i) * Spread;
        sum += texture(RenderTex, TexCoords + offset) * Weight[i];
        sum += texture(RenderTex, TexCoords - offset) * Weight[i];
    }

    FragColor = sum;
}