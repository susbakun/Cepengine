#version 410

layout (location = 0) in vec3 VertexPosition;

uniform mat4 ViewProj;

void main() {
    gl_Position = ViewProj * vec4(VertexPosition, 1.0);
}
