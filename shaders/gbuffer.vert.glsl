#version 410

layout( location = 0 ) in vec3 VertexPosition;
layout( location = 1 ) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;
layout (location = 3) in vec4 VertexTangent;


out vec3 Position;
out vec2 TexCoords;
out vec3 ViewDir; // tangent space
out mat3 TBN; // tangent space -> view space
out vec3 LocalPosition;


uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ProjectionMatrix;

void main() {
    LocalPosition = VertexPosition;
    vec3 norm = normalize(NormalMatrix * VertexNormal);
    vec3 tang = normalize(NormalMatrix * VertexTangent.xyz);
    tang = normalize(tang - norm * dot(norm, tang));
    vec3 binormal = normalize(cross(norm, tang));
    binormal = VertexTangent.w > 0.0 ? binormal : -binormal;

    TBN = mat3(tang, binormal, norm);   // columns = T, B, N

    vec4 pos = ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
    Position = pos.xyz;
    ViewDir = transpose(TBN) * normalize(-pos.xyz); // view -> tangent
    TexCoords = VertexTextures;

    gl_Position = ProjectionMatrix * pos;
}