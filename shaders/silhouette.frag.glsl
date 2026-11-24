#version 410

in vec3 GPosition;
in vec3 GNormal;

uniform struct LightInfo {
    vec4 Position; // Light position in cam coords
    vec3 La; // Ambient Intensity    
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
} Light;

uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
} Material;


uniform vec4 LineColor;
flat in int GIsEdge;

out vec4 FragColor;

const int levels = 3;
const float scaleFactor = 1.0 / levels;


vec3 toonShade() {
    vec3 ambient = Light.La * Material.K;
    vec3 s = normalize(Light.Position.xyz - GPosition.xyz);
    float cosine = dot(s, GNormal);
    vec3 diffuse = Material.K * ceil(cosine * levels) * scaleFactor;

    return ambient + diffuse;
}


void main() {
    if( GIsEdge == 1 ) {
        FragColor = LineColor;
    } else {
        FragColor =  vec4( toonShade(), 1.0 );
    }
}