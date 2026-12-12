#version 410

in float Transp;
in vec2 TexCoords;

uniform sampler2D BaseTex;

out vec4 FragColor;

void main() {
    FragColor = texture(BaseTex, TexCoords);
    FragColor.a *= Transp;
}