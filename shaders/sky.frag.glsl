#version 410

#define PI 3.14159265

in vec2 TexCoords;

uniform sampler2D NoiseTex;
uniform vec4 SkyColor = vec4( 0.3, 0.3, 0.9, 1.0 );
uniform vec4 CloudColor = vec4( 1.0, 1.0, 1.0, 1.0 );

out vec4 FragColor;

void main() {
    vec4 noise = texture(NoiseTex, TexCoords);
    float t = (cos(noise.a * PI) + 1.0) / 2.0;
    vec4 color = mix(SkyColor, CloudColor, t);
    FragColor = vec4(color.rgb, 1.0);
}