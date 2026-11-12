#version 410

in vec4 EyePosition;
in vec3 EyeNormal;
in vec4 ProjTexCoord;


uniform vec3 ProjPosEye;
uniform sampler2D ProjectorTex;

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


vec3 phongModel( vec3 pos, vec3 norm ) {
    vec3 s = normalize(vec3(Light.Position) - pos);
    vec3 v = normalize(-pos.xyz);
    vec3 h = normalize(v + s); 

    vec3 ambient = Light.La * Material.Ka;

    vec3 diffuse = vec3(0.0);
    vec3 spec = vec3(0.0);

    float sDotN = max(dot(s, norm), 0.0);

    if (sDotN > 0.0) {
        diffuse = Light.Ld * Material.Kd * sDotN;
        spec = Light.Ls * Material.Ks * pow(max(dot(h, norm), 0.0), Material.Shininess);
    }

    return ambient + diffuse + spec;
}


out vec4 FragColor;

void main() {
    vec3 color = phongModel(vec3(EyePosition), EyeNormal);

    vec3 toProjector = normalize(ProjPosEye - EyePosition.xyz);

    vec4 projTexColor = vec4(0.0);
    if (ProjTexCoord.z > 0.0 && ProjTexCoord.z < ProjTexCoord.w && dot(EyeNormal, toProjector) > 0.0) 
        projTexColor = textureProj(ProjectorTex, ProjTexCoord);

    FragColor = vec4(color, 1.0) + projTexColor * 0.5;
}