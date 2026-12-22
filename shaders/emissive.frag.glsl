#version 410

in vec3 Position;
in vec2 TexCoords;
in mat3 TBN;
in vec3 LocalPosition;

uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
} Material;

uniform vec3 Glow;
uniform float GlowMinY;   
uniform float GlowMaxY;


out vec4 FragColor;

vec3 shade(vec3 pos, vec3 n, vec3 albedo, float shin, float specStrength);

void main() {
    vec3 n = normalize(TBN[2]);               // third column of TBN is the normal
    if (!gl_FrontFacing) n = -n;

    // clamp so highlights on the metal base stay under the bloom threshold
    vec3 shell = min(shade(Position, n, Material.K, Material.Shininess, 1.0), vec3(1.4));

    float t = smoothstep(GlowMinY, GlowMaxY, LocalPosition.y);
    FragColor = vec4(mix(shell, Glow, t), 1.0);
}