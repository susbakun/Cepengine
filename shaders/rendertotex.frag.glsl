#version 410

in vec3 Position;
in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D RenderTex;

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


out vec4 FragColor;


vec3 phongModel( vec3 pos, vec3 norm ) {
    vec3 texColor = texture(RenderTex, TexCoord).rgb;

    vec3 s = normalize(vec3(Light.Position) - pos);
    vec3 v = normalize(-pos.xyz);
    vec3 h = normalize(v + s); 

    vec3 ambient = Light.La * Material.Ka * texColor;

    vec3 diffuse = vec3(0.0);
    vec3 spec = vec3(0.0);

    float sDotN = max(dot(s, norm), 0.0);

    if (sDotN > 0.0) {
        diffuse = Light.Ld * Material.Kd * sDotN * texColor;
        spec = Light.Ls * Material.Ks * pow(max(dot(h, norm), 0.0), Material.Shininess);
    }

    return ambient + diffuse + spec;
}



void main() {
    FragColor = vec4(phongModel(Position, Normal), 1.0);
}