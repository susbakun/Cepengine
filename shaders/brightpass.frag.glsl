#version 410

in vec2 TexCoords;

uniform float LumThresh;
uniform sampler2D RenderTex;

out vec4 FragColor;


float luminance( vec3 color ) {
    return 0.2126 * color.r + 0.7152 * color.g + 0.0722 * color.b;
}

void main() {
    vec4 color = texture(RenderTex, TexCoords);
    if (luminance(color.rgb) > LumThresh) {
        FragColor = color;
    } else {
        FragColor = vec4(0.0);
    }
}