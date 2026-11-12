#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;


out vec4 EyePosition;
out vec3 EyeNormal;
out vec4 ProjTexCoord;

uniform mat4 ProjectorMatrix;

uniform mat4 ModelMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ViewMatrix;
uniform mat4 ProjectionMatrix;

void main() {
    vec4 pos = vec4(VertexPosition, 1.0);

    EyeNormal = normalize(NormalMatrix * VertexNormal);
    EyePosition = ViewMatrix * ModelMatrix * pos;
    ProjTexCoord = ProjectorMatrix * (ModelMatrix * pos);

    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * pos;
}