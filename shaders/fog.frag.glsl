#version 410

in vec4 Position;
in vec3 Normal;

uniform struct LightInfo {
    vec4 Position; // Light position in cam coords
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


uniform struct FogInfo {
    float MaxDist;
    float MinDist;
    vec3 Color;
} Fog;


out vec4 FragColor;

vec3 phongModel() {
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
    vec3 diffuse = Light.Ld * Material.Kd * sDotN;

    // Specular
    vec3 v = normalize(-Position.xyz);
    vec3 h = normalize(v + s);
    vec3 spec = Light.Ls * Material.Ks * pow(max(dot(h, n), 0.0), Material.Shininess) * sDotN;

    return ambient + diffuse + spec;
}


void main() {
    vec3 shadeColor = phongModel();

    float dist = length(Position.xyz);
    float fogFactor = (Fog.MaxDist - dist) / (Fog.MaxDist - Fog.MinDist);
    fogFactor = clamp(fogFactor, 0.0, 1.0);

    vec3 color = mix(Fog.Color, shadeColor, fogFactor);

    FragColor = vec4(color, 1.0);
}