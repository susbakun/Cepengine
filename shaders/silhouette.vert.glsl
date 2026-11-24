#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;


uniform mat3 NormalMatrix;
uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat4 ProjectionMatrix;


out vec3 VNormal;
out vec3 VPosition;


void main() {
    VNormal = normalize(NormalMatrix * VertexNormal);
    VPosition = vec3(ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0));
    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
}