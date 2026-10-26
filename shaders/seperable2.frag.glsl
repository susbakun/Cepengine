#version 410

in vec3 Color;

const float PI = 3.141592653589793;

out vec4 FragColor;

void main() {
    float fac = 1.0 + 0.5 * cos(gl_FragCoord.x * 100 / PI);
    FragColor = vec4(fac * Color, 1.0);
}