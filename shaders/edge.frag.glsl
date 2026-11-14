#version 410

in vec2 TexCoords;

uniform float EdgeThreshold;
uniform sampler2D RenderTex;

const vec3 lum = vec3(0.2126, 0.7152, 0.0722);

out vec4 FragColor;



// Approximate the brightness of a RGB value
float luminance(vec3 color) {
    return dot(color, lum);
}

const float Sx[9] = float[] (
    -1.0, 0.0, 1.0,
    -2.0, 0.0, 2.0,
    -1.0, 0.0, 1.0
);

const float Sy[9] = float[] (
    -1.0, -2.0, -1.0,
    0.0, 0.0, 0.0,
    1.0, 2.0, 1.0
);

void main() {
    vec2 texelSize = 1.0 / vec2(textureSize(RenderTex, 0));

    float sx = 0.0;
    float sy = 0.0;
    int k = 0;

    for (int j = 1; j >= -1; j--) {
        for (int i = -1; i <= 1; i++) {
            float l = luminance(texture(RenderTex, TexCoords + vec2(i, j) * texelSize).rgb);
            sx += Sx[k] * l;
            sy += Sy[k] * l;
            k++;
        }
    }

    float g = sx * sx + sy * sy;
    vec4 color = vec4(0.0);
    if (g > EdgeThreshold) color =  vec4(1.0);
    else color = vec4(0.0, 0.0, 0.0, 1.0);

    FragColor = color;
}