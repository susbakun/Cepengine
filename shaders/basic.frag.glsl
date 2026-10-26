#version 410

in vec3 TexCoord;

out vec4 FragColor;

void main() {
    float dx = TexCoord.x - 0.5;
    float dy = TexCoord.y - 0.5;
    float dist = sqrt(dx * dx + dy * dy);

    vec4 innerColor = vec4(1.0, 0.0, 0.0, 1.0);
    vec4 outerColor = vec4(1.0, 0.0, 1.0, 1.0);
    
    FragColor = mix(innerColor, outerColor, smoothstep(0.05, 0.1, dist));
}