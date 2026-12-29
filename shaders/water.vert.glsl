#version 410

layout (location = 0 ) in vec3 VertexPosition;


uniform mat4 MVP;

out vec2 TexCoords;
out vec4 ClipSpacePos;

const float Tiling = 6.0;

void main()
{
    TexCoords = vec2(VertexPosition.x / 2.0 + 0.5, VertexPosition.y / 2.0 + 0.5) * Tiling;
    ClipSpacePos = MVP * vec4(VertexPosition.x, VertexPosition.y, 0.0, 1.0);
    gl_Position = ClipSpacePos;
}
