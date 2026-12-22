#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 4) in ivec4 VertexBoneIds;
layout (location = 5) in vec4 VertexWeights;

const int MAX_BONES = 100;
uniform mat4 FinalBonesMatrices[MAX_BONES];

uniform mat4 LightMVP; // lightProjection * lightView * model

void main() {
    mat4 skin = mat4(0.0);
    float total = 0.0;
    for (int i = 0; i < 4; i++) {
        int id = VertexBoneIds[i];
        if (id < 0 || id >= MAX_BONES || VertexWeights[i] <= 0.0) continue;
        skin += FinalBonesMatrices[id] * VertexWeights[i];
        total += VertexWeights[i];
    }

    if (total > 0.0) skin /= total;
    else skin = mat4(1.0);   // static meshes pass through unchanged

    gl_Position = LightMVP * skin * vec4(VertexPosition, 1.0);
}