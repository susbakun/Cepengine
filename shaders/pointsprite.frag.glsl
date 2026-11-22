#version 410

in vec2 TexCoords;
uniform sampler2D BaseTex;
out vec4 FragColor;

void main() {
    FragColor = vec4(texture(BaseTex, TexCoords).rgb, 1.0);
}