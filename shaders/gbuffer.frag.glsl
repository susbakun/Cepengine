#version 410

layout (location = 0) out vec3 PositionData;
layout (location = 1) out vec3 NormalData;
layout (location = 2) out vec4 ColorData;
layout (location = 3) out float SpecData;


in vec3 Position;
in vec2 TexCoords;
in vec3 ViewDir; // tangent space
in mat3 TBN; // tangent space -> view space

uniform sampler2D BaseTex;
uniform sampler2D NormalMap;
uniform sampler2D HeightMap;
uniform sampler2D SpecularMap;

const float bumpScale = 0.015;


uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
} Material;


vec2 findOffset(vec3 v) {
    int nSteps = int(mix(60, 10, abs(v.z)));
    float htStep = 1.0 / nSteps;
    vec2 deltaT = (v.xy * bumpScale) / (v.z * nSteps);
    float ht = 1.0;
    vec2 tc = TexCoords;
    float height = texture(HeightMap, tc).r;

    while (height < ht) {
        ht -= htStep;
        tc -= deltaT;
        height = texture(HeightMap, tc).r;
    }
    return tc;
}

void main() {
    vec2 tc = findOffset(normalize(ViewDir));

    vec3 n = texture(NormalMap, tc).rgb;
    n = normalize(2.0 * n - 1.0);
    if (!gl_FrontFacing) n = -n;


    PositionData = Position;
    NormalData = normalize(TBN * n); // tangent -> view
    ColorData = vec4(Material.K * texture(BaseTex, TexCoords).rgb,
                        Material.Shininess);
    SpecData = texture(SpecularMap, tc).r;
}