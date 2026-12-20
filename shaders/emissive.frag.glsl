#version 410

in vec3 Position;
in vec2 TexCoords;
in mat3 TBN;
in vec3 LocalPosition;

uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
} Material;

uniform struct LightInfo {
    vec4 Position;       // view space
    vec3 La;
    vec3 Ld;
    vec3 Ls;
    vec3 Atten;
} Light;

uniform struct SpotLightInfo {
    vec4 Position;       // view space
    vec3 La;
    vec3 Ld;
    vec3 Ls;
    vec3 Atten;
    vec3 Direction;      // view space
    float Exponent;
    float Cutoff;
    bool Enabled;
} Spot;

uniform vec3 Glow;
uniform float GlowMinY;   
uniform float GlowMaxY;


out vec4 FragColor;

vec3 phong(vec3 pos, vec3 n, vec3 albedo) {
    float shin = max(Material.Shininess, 1.0);   // an MTL with Ns 0 would make the specular flat
    vec3 v = normalize(-pos);

    // Point light
    vec3 toLight = Light.Position.xyz - pos;
    float d = length(toLight);
    vec3 s = toLight / d;
    float att = 1.0 / (Light.Atten.x + Light.Atten.y * d + Light.Atten.z * d * d);
    float sDotN = max(dot(s, n), 0.0);
    vec3 color = Light.La * albedo;
    if (sDotN > 0.0) {
        vec3 h = normalize(v + s);
        vec3 diff = Light.Ld * albedo * sDotN;
        vec3 spec = Light.Ls * pow(max(dot(h, n), 0.0), shin);
        color += att * (diff + spec);
    }

    // Spot light
    if (Spot.Enabled) {
        toLight = Spot.Position.xyz - pos;
        d = length(toLight);
        s = toLight / d;
        float cosAng = dot(-s, normalize(Spot.Direction));
        color += Spot.La * albedo;
        if (acos(cosAng) < Spot.Cutoff) {
            att = 1.0 / (Spot.Atten.x + Spot.Atten.y * d + Spot.Atten.z * d * d);
            sDotN = max(dot(s, n), 0.0);
            vec3 h = normalize(v + s);
            vec3 diff = Spot.Ld * albedo * sDotN;
            vec3 spec = Spot.Ls * pow(max(dot(h, n), 0.0), shin) * sDotN;
            color += att * pow(cosAng, Spot.Exponent) * (diff + spec);
        }
    }
    return color;
}

void main() {
    vec3 n = normalize(TBN[2]);               // third column of TBN is the normal
    if (!gl_FrontFacing) n = -n;

    // clamp so highlights on the metal base stay under the bloom threshold
    vec3 shell = min(phong(Position, n, Material.K), vec3(1.4));

    float t = smoothstep(GlowMinY, GlowMaxY, LocalPosition.y);
    FragColor = vec4(mix(shell, Glow, t), 1.0);
}