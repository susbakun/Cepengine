#version 410

in vec4 Position;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D NoiseTex;

uniform float LowThreshold;
uniform float HighThreshold;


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


out vec4 FragColor;

vec3 phongModel() {
    vec3 ambient = Light.La;
    vec3 n = Normal;
    vec3 s = normalize(Light.Position.xyz - Position.xyz);
    vec3 v = normalize(-Position.xyz);
    vec3 r = reflect( -s, n );
    float sDotN = max( dot(s,n), 0.0 );
    vec3 diffuse = Light.Ld * Material.K * sDotN;
    vec3 spec = vec3(0.0);
    if( sDotN > 0.0 )
        spec = Light.Ls * Material.K *
            pow( max( dot(r,v), 0.0 ), Material.Shininess );

    return ambient + diffuse + spec;
}

void main() {
    vec4 noise = texture(NoiseTex, TexCoords);

    if (noise.a < LowThreshold) discard;
    if (noise.a > HighThreshold) discard;

    vec3 color = phongModel();
    FragColor = vec4(color, 1.0);
}