#version 410

in vec2 TexCoords;

uniform sampler2D NoiseTex;

uniform vec4 DarkWoodColor = vec4( 0.8, 0.5, 0.1, 1.0 );
uniform vec4 LightWoodColor = vec4( 1.0, 0.75, 0.25, 1.0 );
uniform mat4 Slice;

out vec4 FragColor;

void main() {
    // Transform the texture coordinates to define the
    // "slice" of the log
    vec4 cyl = Slice * vec4(TexCoords.st, 0.0, 1.0);

    // The distance from the log's y axis
    float dist = length(cyl.xz);

    // Perturb the distance using the noise texture
    vec4 noise = texture(NoiseTex, TexCoords);
    dist += noise.a;

    // Determine the color as a mixture of the light and
    // dark wood color
    float t = 1.0 - abs(fract(dist) * 2.0 - 1.0);
    t = smoothstep(0.2, 0.5, t);
    vec4 color = mix(DarkWoodColor, LightWoodColor, t);

    FragColor = vec4(color.rgb, 1.0);
}