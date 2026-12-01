#version 410

in vec2 TexCoords;

uniform sampler2D PositionTex;
uniform sampler2D NormalTex;
uniform sampler2D ColorTex;
uniform sampler2D AoTex;
uniform sampler2DShadow ShadowMap;

uniform mat4 ShadowMatrix;

uniform struct LightInfo {
    vec4 Position; // view space
    vec3 La; vec3 Ld; vec3 Ls;
} Light;

uniform struct SpotLightInfo {
    vec4 Position; // view space
    vec3 La; vec3 Ld; vec3 Ls;
    vec3 Direction; // view space
    float Exponent;
    float Cutoff;
} Spot;

out vec4 FragColor;

float shadowFactor(vec4 sc) {
    if (sc.w <= 0.0) return 1.0;           // behind the light
    float sum = 0.0;
    sum += textureProjOffset(ShadowMap, sc, ivec2(-1, -1));
    sum += textureProjOffset(ShadowMap, sc, ivec2(1, -1));
    sum += textureProjOffset(ShadowMap, sc, ivec2(-1, 1));
    sum += textureProjOffset(ShadowMap, sc, ivec2(1, 1));
    sum *= 0.25;
    return sum;
}

vec3 phong() {
    vec3 n = texture(NormalTex, TexCoords).xyz;
    if (dot(n, n) == 0.0) discard;      // empty pixel: keep the skybox

    vec3 pos    = texture(PositionTex, TexCoords).xyz;
    vec4 c      = texture(ColorTex, TexCoords);
    vec3 albedo = c.rgb;
    float shin  = c.a;

    vec3 v = normalize(-pos);

    // Point light
    vec3 s = normalize(Light.Position.xyz - pos);
    vec3 h = normalize(v + s);
    float sDotN = max(dot(s, n), 0.0);
    float ao = texture(AoTex, TexCoords).r;
    vec3 color = Light.La * albedo * ao;
    if (sDotN > 0.0)
        color += Light.Ld * albedo * sDotN
               + Light.Ls * pow(max(dot(h, n), 0.0), shin);

    // Spot light
    s = normalize(Spot.Position.xyz - pos);
    h = normalize(v + s);
    vec4 sc = ShadowMatrix * vec4(pos, 1.0);
    float sf = shadowFactor(sc);
    float cosAng = dot(-s, normalize(Spot.Direction));
    color += Spot.La * albedo * ao;
    if (acos(cosAng) < Spot.Cutoff) {
        sDotN = max(dot(s, n), 0.0);
        float scale = pow(cosAng, Spot.Exponent);
        color += scale * sf * (Spot.Ld * albedo * sDotN
               + Spot.Ls * pow(max(dot(h, n), 0.0), shin) * sDotN);
    }
    return color;
}

void main() {
    vec3 color = phong();
    FragColor = vec4(color, 1.0);
}