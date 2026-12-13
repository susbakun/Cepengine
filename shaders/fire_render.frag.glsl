#version 410

in float Transp;
in vec2 TexCoords;

uniform sampler2D BaseTex;

out vec4 FragColor;

void main() {
    FragColor = texture(BaseTex, TexCoords);

    // Mix with black as it gets older, to simulate a bit of smoke
    FragColor = vec4(mix(vec3(0.0, 0.0, 0.0), FragColor.rgb, Transp), FragColor.a);
    FragColor.a *= Transp;
}