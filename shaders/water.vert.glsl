#version 410

layout (location = 0 ) in vec3 VertexPosition;
layout (location = 1 ) in vec3 VertexNormal;
layout (location = 3) in vec4 VertexTangent;



uniform mat4 ModelViewMatrix;
uniform mat4 MVP;
uniform vec3 CameraPosition;
uniform mat3 NormalMatrix;


out vec2 TexCoords;
out vec4 ClipSpacePos;
out vec3 ViewPos;
out mat3 TBN;

const float Tiling = 6.0;

void main()
{
    TexCoords = vec2(VertexPosition.x / 2.0 + 0.5, VertexPosition.y / 2.0 + 0.5) * Tiling;

    vec3 n = normalize(NormalMatrix * VertexNormal);
    vec3 t = normalize(NormalMatrix * VertexTangent.xyz);
    TBN = mat3(t, normalize(cross(n, t)) * VertexTangent.w, n);

    ViewPos = vec3(ModelViewMatrix * vec4(VertexPosition, 1.0));
    ClipSpacePos = MVP * vec4(VertexPosition, 1.0);

    gl_Position = ClipSpacePos;
}
