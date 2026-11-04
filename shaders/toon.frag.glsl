#version 410

in vec4 Position;
in vec3 Normal;

uniform struct LightInfo {
    vec4 Position; // Light position in world space
    vec3 La; // Ambient Intensity    
    vec3 Ld; // Diffuse Intensity
} Light;




uniform struct MaterialInfo {
    vec3 Ka; // Ambient refelectivity
    vec3 Kd; // Diffuse reflectivity
} Material;


out vec4 FragColor;

const int levels = 3;
const float scaleFactor = 1.0 / levels;

vec3 toonShade() {
    // ambient
    vec3 ambient = Light.La * Material.Ka;
    
    // Diffuse
    vec3 s;
    // check if the provided Light.Position is a direction or a position
    // and set s correspondingly
    if (Light.Position.w == 0.0) {
        s = normalize(Light.Position.xyz);
    } else {
        s  = normalize(vec3(Light.Position - Position));
    }

    float sDotN = max(dot(s, Normal), 0.0);
    vec3 diffuse = Light.Ld * Material.Kd * floor(sDotN * levels) * scaleFactor;

    return ambient + diffuse;
}


void main() {
    FragColor = vec4(toonShade(), 1.0);
}