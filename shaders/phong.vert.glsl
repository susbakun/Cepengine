#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;

out vec3 FrontColor;
out vec3 BackColor;

uniform struct LightInfo {
    vec4 Position; // Light position in world space
    vec3 La; // Ambient Intensity    
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
} Light;


uniform struct MaterialInfo {
    vec3 Ka; // Ambient refelectivity
    vec3 Kd; // Diffuse reflectivity
    vec3 Ks; // Specular reflectivity
    float Shininess; // Specular shininess factor
} Material;

uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ProjectionMatrix;

vec3 phongModel(vec3 tnorm, vec4 camCoords) {
    vec4 lightPos = ViewMatrix * Light.Position;
    // ambient
    vec3 ambient = Light.La * Material.Ka;
    
    // Diffuse
    vec3 s = normalize(vec3(lightPos - camCoords));
    float sDotN = max(dot(s, tnorm), 0.0);
    vec3 diffuse = Light.Ld * Material.Kd * sDotN;

    // Specular
    vec3 v = normalize(-camCoords.xyz);
    vec3 r = reflect(-s, tnorm);    
    vec3 spec = Light.Ls * Material.Ks * pow(max(dot(r, v), 0.0), Material.Shininess) * sDotN;

    return ambient + diffuse + spec;
}

void main() {
    // Convert normal and position to eye coords
    vec3 tnorm = normalize(NormalMatrix * VertexNormal);
    vec4 camCoords = ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);

    FrontColor = phongModel(tnorm, camCoords);
    BackColor = phongModel(-tnorm, camCoords);

    // Convert position to clip coordinates and pass along
    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
}