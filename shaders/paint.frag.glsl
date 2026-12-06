#version 410

in vec4 Position;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D NoiseTex;

uniform vec3 PaintColor = vec3(1.0);
uniform float Threshold = 0.68;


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

uniform float Scale = 8.0;


out vec4 FragColor;

vec3 phongModel(vec3 Kd) {
    vec3 ambient = Light.La;
    vec3 n = Normal;
    vec3 s = normalize(Light.Position.xyz - Position.xyz);
    vec3 v = normalize(-Position.xyz);
    vec3 r = reflect( -s, n );
    float sDotN = max( dot(s,n), 0.0 );
    vec3 diffuse = Light.Ld * Kd * sDotN;
    vec3 spec = vec3(0.0);
    if( sDotN > 0.0 )
        spec = Light.Ls *
            pow( max( dot(r,v), 0.0 ), Material.Shininess );

    return ambient + diffuse + spec;
}

void main() {
    vec4 noise = texture(NoiseTex, TexCoords * Scale);
    vec3 color = Material.K;

    if (noise.a > Threshold) color = PaintColor;

    FragColor = vec4(phongModel(color), 1.0);
}