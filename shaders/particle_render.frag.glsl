#version 410

in float Transp;
in vec2 TexCoords;

out vec4 FragColor;

void main() {
    float d = length(TexCoords - vec2(0.5)) * 2.0;  // 0 at the centre, 1 at the edge
    float alpha = smoothstep(1.0, 0.0, d);
    FragColor = vec4(1.0, 0.8, 0.4, alpha * Transp);
}