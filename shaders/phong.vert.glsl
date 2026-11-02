#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexNormal;
layout (location = 2) in vec2 VertexTextures;

out vec3 FrontColor;
out vec3 BackColor;

uniform struct LightInfo {
    vec4 Position; // Light position in world space
    vec3 La; // Ambient Intensity    
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
} lights[5];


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



vec3 phongModel(int light, vec3 tnorm, vec4 camCoords) {
    vec4 lightPos = ViewMatrix * lights[light].Position;
    // ambient
    vec3 ambient = lights[light].La * Material.Ka;
    
    // Diffuse
    vec3 s;
    // check if the provided lightPos is a direction or a position
    // and set s correspondingly
    if (lightPos.w == 0.0) {
        s = normalize(lightPos.xyz);
    } else {
        s  = normalize(vec3(lightPos - camCoords));
    }

    float sDotN = max(dot(s, tnorm), 0.0);
    vec3 diffuse = lights[light].Ld * Material.Kd * sDotN;

    // Specular
    vec3 v = normalize(-camCoords.xyz);
    vec3 r = reflect(-s, tnorm);    
    vec3 spec = lights[light].Ls * Material.Ks * pow(max(dot(r, v), 0.0), Material.Shininess) * sDotN;

    return ambient + diffuse + spec;
}

void main() {
    // Convert normal and position to eye coords
    vec3 tnorm = normalize(NormalMatrix * VertexNormal);
    vec4 camCoords = ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);

    FrontColor = vec3(0.0);
    BackColor = vec3(0.0);

    for (int i = 0; i < 5; i++) {
        FrontColor += phongModel(i, tnorm, camCoords);
        BackColor += phongModel(i, -tnorm, camCoords);
    }


    // Convert position to clip coordinates and pass along
    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * vec4(VertexPosition, 1.0);
}