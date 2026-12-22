#version 410

layout( location = 0 ) in vec3 VertexPosition;
layout( location = 1 ) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;
layout (location = 3) in vec4 VertexTangent;
layout (location = 4) in ivec4 VertexBoneIds;
layout (location = 5) in vec4 Vertexweights;


out vec3 Position;
out vec2 TexCoords;
out vec3 ViewDir; // tangent space
out mat3 TBN; // tangent space -> view space
out vec3 LocalPosition;


uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ProjectionMatrix;

const int MAX_BONES = 100;
const int MAX_BONE_INFLUENCE = 4;
uniform mat4 FinalBonesMatrices[MAX_BONES];

void main() {
    vec4 totalPosition = vec4(0.0);
    for (int i = 0; i < MAX_BONE_INFLUENCE; i++) {
        if (VertexBoneIds[i] == -1)
            continue;
        if (VertexBoneIds[i] >= MAX_BONES) {
            totalPosition = vec4(pos, 1.0);
            break;
        }
        vec4 localPosition = FinalBonesMatrices[VertexBoneIds[i]] * vec4(pos, 1.0);
        totalPosition += localPosition * Vertexweights[i];
        vec3 localNormal = mat3(FinalBonesMatrices[VertexBoneIds[i]]) * norm;
    }

    LocalPosition = VertexPosition;
    vec3 norm = normalize(NormalMatrix * VertexNormal);
    vec3 tang = normalize(NormalMatrix * VertexTangent.xyz);
    tang = normalize(tang - norm * dot(norm, tang));
    vec3 binormal = normalize(cross(norm, tang));
    binormal = VertexTangent.w > 0.0 ? binormal : -binormal;

    TBN = mat3(tang, binormal, norm);   // columns = T, B, N

    vec4 pos = ViewMatrix * ModelMatrix * vec4(totalPosition, 1.0);
    Position = pos.xyz;
    ViewDir = transpose(TBN) * normalize(-pos.xyz); // view -> tangent

    gl_Position = ProjectionMatrix * pos;

    TexCoords = VertexTextures;
}