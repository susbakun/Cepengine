#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;

out vec2 TexCoords;

void main() {
    TexCoords = VertexTextures;
    
    gl_Position = vec4(vec2(VertexPosition.x, VertexPosition.y), 0.0, 1.0);
}