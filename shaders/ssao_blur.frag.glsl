#version 410

in vec2 TexCoords;
uniform sampler2D AoTex;
out float AoOut;

void main() {
    vec2 texel = 1.0 / vec2(textureSize(AoTex, 0));
    float sum = 0.0;
    for (int i = -2; i <= 2; i++) {
        for (int j = -2; j <= 2; j++) {
            sum += texture(AoTex, TexCoords + texel * vec2(i, j)).r;
        }
    }

    AoOut = sum / 16.0;
}