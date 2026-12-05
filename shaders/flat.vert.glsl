#version 410

layout (location = 0) in vec3 VertexPosition;


void main() {
    gl_Position = vec4(vec2(VertexPosition.x, VertexPosition.y), 0.0, 1.0);
}