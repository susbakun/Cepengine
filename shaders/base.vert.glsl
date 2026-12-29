#version 410

layout (location = 0 ) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;


uniform mat4 ModelViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 MVP;

out vec4 Position;
out vec3 Normal;
out vec2 TexCoords;

void main()
{
    Position = ModelViewMatrix * vec4(VertexPosition,1.0);
    Normal = NormalMatrix * VertexNormal;
    TexCoords = VertexTextures;
    gl_Position = MVP * vec4(VertexPosition, 1.0);
}
