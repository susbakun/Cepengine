#version 410

layout (location = 0 ) in vec3 VertexPosition;
layout (location = 1 ) in vec3 VertexNormal;


uniform mat4 ModelMatrix;
uniform mat4 MVP;
uniform vec3 CameraPosition;
uniform mat3 NormalMatrix;


out vec2 TexCoords;
out vec4 ClipSpacePos;
out vec3 ToCameraVector;
out vec3 Normal;

const float Tiling = 6.0;

void main()
{
    vec4 worldPosition = ModelMatrix * vec4(VertexPosition.x, VertexPosition.y, 0.0, 1.0);
    TexCoords = vec2(VertexPosition.x / 2.0 + 0.5, VertexPosition.y / 2.0 + 0.5) * Tiling;
    ClipSpacePos = MVP * vec4(VertexPosition.x, VertexPosition.y, 0.0, 1.0);
    ToCameraVector = CameraPosition - worldPosition.xyz;
    Normal = normalize(NormalMatrix * VertexNormal);
    gl_Position = ClipSpacePos;
}
