#version 410

uniform samplerCube SkyBoxTex;

in vec3 Vec;

out vec4 FragColor;

void main() {
    vec3 texColor = texture(SkyBoxTex, normalize(Vec)).rgb;
    FragColor = vec4(texColor, 1.0);
}