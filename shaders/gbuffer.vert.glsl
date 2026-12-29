#version 410

layout( location = 0 ) in vec3 VertexPosition;
layout( location = 1 ) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;
layout (location = 3) in vec4 VertexTangent;
layout (location = 4) in ivec4 VertexBoneIds;
layout (location = 5) in vec4 VertexWeights;


out vec3 Position;
out vec2 TexCoords;
out vec3 ViewDir; // tangent space
out mat3 TBN; // tangent space -> view space
out vec3 LocalPosition;


uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ProjectionMatrix;

uniform vec4 ClipPlane;

const int MAX_BONES = 100;
const int MAX_BONE_INFLUENCE = 4;
uniform mat4 FinalBonesMatrices[MAX_BONES];

void main() {
    mat4 skinMatrix = mat4(0.0);
    float totalWeight = 0.0;

    for (int i = 0; i < MAX_BONE_INFLUENCE; i++) {
        int boneId = VertexBoneIds[i];
        float weight = VertexWeights[i];
        if (boneId < 0 || boneId >= MAX_BONES || weight <= 0.0)
            continue;

        skinMatrix += FinalBonesMatrices[boneId] * weight;
        totalWeight += weight;
    }

    if (totalWeight > 0.0) {
        skinMatrix /= totalWeight;
    } else {
        skinMatrix = mat4(1.0);
    }

    vec4 localPosition = skinMatrix * vec4(VertexPosition, 1.0);

    mat3 skinNormalMatrix = transpose(inverse(mat3(skinMatrix)));
    vec3 localNormal = normalize(skinNormalMatrix * VertexNormal);

    vec3 localTangent = normalize(skinNormalMatrix * VertexTangent.xyz);

    vec4 viewPosition = ViewMatrix * ModelMatrix * localPosition;

    vec3 norm = normalize(NormalMatrix * localNormal);
    vec3 tang = normalize(NormalMatrix * localTangent);
    tang = normalize(tang - norm * dot(tang, norm));
    vec3 binormal = normalize(cross(norm, tang));
    binormal = VertexTangent.w > 0.0
        ? binormal
        : -binormal;

    TBN = mat3(tang, binormal, norm);

    LocalPosition = localPosition.xyz;
    Position = viewPosition.xyz;

    TexCoords = VertexTextures;

    ViewDir = transpose(TBN) * normalize(-viewPosition.xyz); // View space -> Tangent space

    gl_ClipDistance[0] = dot(ModelMatrix * localPosition, ClipPlane);

    gl_Position = ProjectionMatrix * viewPosition;
}
