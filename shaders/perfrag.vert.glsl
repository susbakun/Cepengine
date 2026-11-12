#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;
layout (location = 3) in vec4 VertexTangent;

uniform struct LightInfo {
    vec4 Position; // Light position in cam coords
    vec3 La; // Ambient Intensity    
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
} Light;

uniform struct SpotLightInfo {
    vec4 Position; // Position in cam coords
    vec3 La; // Ambient Intensity
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
    vec3 Direction; // Direction of the spotlight in cam coords
    float Exponent; // Attenuation
    float Cutoff; // Cutoff angle (between 0 and pi / 2)
} Spot;


uniform mat4 ModelMatrix;
uniform mat4 ViewMatrix;
uniform mat3 NormalMatrix;
uniform mat4 ProjectionMatrix;

out vec3 LightDir;
out vec3 SpotDir;
out vec3 ObjToSpotDir;
out vec2 TexCoords;
out vec3 ViewDir;

void main() {
    // Transform normal and tangent to eye space
    vec3 norm = normalize(NormalMatrix * VertexNormal);
    vec3 tang = normalize(NormalMatrix * VertexTangent.xyz);
    tang = normalize(tang - norm * dot(norm, tang));
    // Compute the binormal
    vec3 binormal = normalize(cross(norm, tang));
    binormal = VertexTangent.w > 0.0 ? binormal : -binormal;

    // Matrix for transformation to tangent space
    mat3 toObjectLocal = mat3(
        tang.x, binormal.x, norm.x, 
        tang.y, binormal.y, norm.y, 
        tang.z, binormal.z, norm.z);

    // Get the position in eye coordinates
    vec3 pos = (ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0)).xyz;

    // Transform light dir and view dir to tangent space
    LightDir = toObjectLocal * (Light.Position.xyz - pos);
    ViewDir = toObjectLocal * normalize(-pos);
    SpotDir = toObjectLocal * Spot.Direction;
    ObjToSpotDir = toObjectLocal * (Spot.Position.xyz - pos);


    // Pass along the texture coordinate
    TexCoords = VertexTextures;
    
    // Convert position to clip coordinates and pass along
    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
}