#version 410

layout( location = 0 ) in vec3 VertexPosition;
layout( location = 1 ) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;

out vec3 Position;
out vec3 Normal;
out vec2 TexCoords;


uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ProjectionMatrix;

void main() {
    Normal = normalize(NormalMatrix * VertexNormal);
    Position = vec3(ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0));
    TexCoords = VertexTextures;

    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
}