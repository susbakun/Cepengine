#version 410

const int MAX_POINT_LIGHTS = 8;       // = kMaxPointLights
const int MAX_SHADOW_LIGHTS = 4;      // = kMaxShadowLights

uniform struct LightInfo {
    vec4 Position; // view space
    vec3 La; 
    vec3 Ld; 
    vec3 Ls;
    vec3 Atten;
} PointLights[MAX_POINT_LIGHTS];

uniform struct SpotLightInfo {
    vec4 Position; // view space
    vec3 La; 
    vec3 Ld; 
    vec3 Ls;
    vec3 Atten;
    vec3 Direction; // view space
    float Exponent;
    float Cutoff;
    bool Enabled;
} Spot;

uniform int NumPointLights;
uniform vec3 GlobalAmbient;

float ambientOcclusion();
float pointShadow(int light, vec3 lightPos, vec3 viewPos);
float spotShadow(vec3 pos);


vec3 shade(vec3 pos, vec3 n, vec3 albedo, float shin, float specStrength) {
    vec3 v = normalize(-pos);
    float ao = ambientOcclusion();
    vec3 color = GlobalAmbient * albedo * ao;


    // Point lights
    for (int i = 0; i < NumPointLights; i++) {
        vec3 toLight = PointLights[i].Position.xyz - pos;
        vec3 s = normalize(toLight);
        float d = length(toLight);
        vec3 A = PointLights[i].Atten;
        float att = 1.0 / (A.x + A.y * d + A.z * d * d);
        if (att < 0.05) continue;                    // too far to matter: skip everything below

        vec3 h = normalize(v + s);
        float sDotN = max(dot(s, n), 0.0);
        if (sDotN > 0.0){
            float pointSf = (i < MAX_SHADOW_LIGHTS) ? pointShadow(i, PointLights[i].Position.xyz, pos) : 1.0;
            vec3 diff = PointLights[i].Ld * albedo * sDotN;
            vec3 spec = PointLights[i].Ls * pow(max(dot(h, n), 0.0), shin) * specStrength;
            color += att * pointSf * (diff + spec);
        }
    }

    // Spot light
    if (Spot.Enabled) {
        vec3 toLight = Spot.Position.xyz - pos;
        float d = length(toLight);
        vec3 s = normalize(toLight);
        float att = 1.0 / (Spot.Atten.x + Spot.Atten.y * d + Spot.Atten.z * d * d);
        vec3 h = normalize(v + s);
        float cosAng = dot(-s, normalize(Spot.Direction));
        color += Spot.La * albedo * ao;
        if (acos(cosAng) < Spot.Cutoff) {
            float sDotN = max(dot(s, n), 0.0);
            float scale = pow(cosAng, Spot.Exponent);
            vec3 diff = Spot.Ld * albedo * sDotN;
            vec3 spec = Spot.Ls * pow(max(dot(h, n), 0.0), shin) * sDotN * specStrength;
            float spotSf = spotShadow(pos);
            color += att * scale * spotSf * (diff + spec);
        }
    }
    return color;
}
