#version 410

layout (location = 0) out vec4 Accum;
layout (location = 1) out float Reveal;

in vec3 Position;
in vec2 TexCoords;
in vec3 ViewDir;
in mat3 TBN;

uniform sampler2D BaseTex;
uniform sampler2D NormalMap;

uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
    float Alpha;
} Material;


uniform struct LightInfo {
    vec4 Position; // view space
    vec3 La; 
    vec3 Ld; 
    vec3 Ls;
    vec3 Atten;
} Light;

uniform struct SpotLightInfo {
    vec4 Position; // view space
    vec3 La; 
    vec3 Ld; 
    vec3 Ls;
    vec3 Atten;
    vec3 Direction; // view space
    float Exponent;
    float Cutoff;
} Spot;


vec3 shade(vec3 pos, vec3 n, vec3 albedo, float shin) {
    vec3 v = normalize(-pos);

    // Point light
    vec3 toLight = Light.Position.xyz - pos;
    vec3 s = normalize(toLight);
    float d = length(toLight);
    float att = 1.0 / (Light.Atten.x + Light.Atten.y * d + Light.Atten.z * d * d);
    vec3 h = normalize(v + s);
    float sDotN = max(dot(s, n), 0.0);
    vec3 color = Light.La * albedo;
    if (sDotN > 0.0){
        vec3 diff = Light.Ld * albedo * sDotN;
        vec3 spec = Light.Ls * pow(max(dot(h, n), 0.0), shin);
        color += att * (diff + spec);
    }

    // Spot light
    toLight = Spot.Position.xyz - pos;
    d = length(toLight);
    s = normalize(toLight);
    att = 1.0 / (Spot.Atten.x + Spot.Atten.y * d + Spot.Atten.z * d * d);
    h = normalize(v + s);
    float cosAng = dot(-s, normalize(Spot.Direction));
    color += Spot.La * albedo;
    if (acos(cosAng) < Spot.Cutoff) {
        sDotN = max(dot(s, n), 0.0);
        float scale = pow(cosAng, Spot.Exponent);
        vec3 diff = Spot.Ld * albedo * sDotN;
        vec3 spec = Spot.Ls * pow(max(dot(h, n), 0.0), shin) * sDotN;
        color += att * scale * sf * (diff + spec);
    }
    return color;
}


void main() {
    vec3 n = normalize(TBN * (2.0 * texture(NormalMap, TexCoords).rgb - 1.0));
    if (!gl_FrontFacing) n = -n;

    vec4 baseColor = texture(BaseTex, TexCoords);
    vec3 albedo = Material.K * baseColor.rgb;
    float a = Material.Alpha * baseColor.a;
    vec3 color  = shade(Position, n, albedo, Material.Shininess);

    // Depth weight: nearer glass counts more (McGuire & Bavoil)
    float z = abs(Position.z);
    float w = a * clamp(10.0 / (1e-5 + pow(z / 5.0, 2.0) + pow(z / 200.0, 6.0)), 1e-2, 3e3);

    Accum = vec4(color * a, a) * w;
    Reveal = a;
}