#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;


uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ProjectionMatrix;

out vec4 Position;
out vec3 Normal;
out vec2 TexCoords;

void main() {
    // Convert normal and position to eye coords
    Position = ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
    Normal = normalize(NormalMatrix * VertexNormal);
    TexCoords = VertexTextures;

    // Convert position to clip coordinates and pass along
    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
}