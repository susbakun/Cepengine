#version 410

layout (location = 0) in vec3 VertexPosition;

uniform mat4 LightMVP; // lightProjection * lightView * model

void main() {
    gl_Position = LightMVP * vec4(VertexPosition, 1.0);
}