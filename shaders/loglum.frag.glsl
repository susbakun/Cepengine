#version 410


in vec2 TexCoords;

uniform sampler2D RenderTex;

out vec4 FragColor;

const vec3 lumW = vec3(0.2126, 0.7152, 0.0722);

void main() {
    vec3 c = texture(RenderTex, TexCoords).rgb;
    FragColor = vec4(log(dot(lumW, c) + 0.0001), 0.0, 0.0, 1.0);
}