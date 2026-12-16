#version 410

in vec2 TexCoords;

uniform vec3 TextColor;
uniform sampler2D Glyph;

out vec4 FragColor;

void main() {
    float coverage = texture(Glyph, TexCoords).r;
    FragColor = vec4(TextColor, coverage);
}