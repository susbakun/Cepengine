#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;

uniform vec3 WorldCameraPosition;
uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat4 ProjectionMatrix;

uniform struct MaterialInfo {
    float Eta; // Ratio of the indices of refraction
} Material;

out vec3 ReflectDir;
out vec3 RefractDir;
out float CosTheta;


void main() {
    vec3 worldPos = vec3(ModelMatrix * vec4(VertexPosition, 1.0));
    vec3 worldNorm = normalize(mat3(transpose(inverse(ModelMatrix))) * VertexNormal);
    vec3 worldView = normalize(WorldCameraPosition - worldPos);
    
    ReflectDir = reflect(-worldView, worldNorm);
    RefractDir = refract(-worldView, worldNorm, Material.Eta);
    CosTheta = dot(worldView, worldNorm); // v.n

    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
}