#version 410

layout (location = 0) out vec3 PositionData;
layout (location = 1) out vec3 NormalData;
layout (location = 2) out vec4 ColorData;


in vec3 Position;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D BaseTex;

uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
} Material;

void main() {
    PositionData = Position;
    NormalData = Normal;
    ColorData = vec4(Material.K * texture(BaseTex, TexCoords).rgb,
                        Material.Shininess);
}