#version 410

in vec2 TexCoords;

uniform sampler2D PositionTex;
uniform sampler2D NormalTex;
uniform sampler2D ColorTex;
uniform sampler2D AoTex;
uniform sampler2DShadow ShadowMap;
uniform sampler3D OffsetTex;
uniform samplerCubeShadow PointShadowMap;


uniform mat4 InvViewMatrix;
uniform float PointNear;
uniform float PointFar;
uniform float Radius;
uniform mat4 SpotShadowMatrix;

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
    bool Enabled;
} Spot;

out vec4 FragColor;

// Point Light
vec3 sampleOffsetDirections[20] = vec3[]
(
   vec3( 1,  1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1), vec3(-1,  1,  1), 
   vec3( 1,  1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1,  1, -1),
   vec3( 1,  1,  0), vec3( 1, -1,  0), vec3(-1, -1,  0), vec3(-1,  1,  0),
   vec3( 1,  0,  1), vec3(-1,  0,  1), vec3( 1,  0, -1), vec3(-1,  0, -1),
   vec3( 0,  1,  1), vec3( 0, -1,  1), vec3( 0, -1, -1), vec3( 0,  1, -1)
); 
const float bias   = 0.15;
const int samples  = 20;
const float diskRadius = 0.05;
//////////////////////


float pointShadowFactor(vec3 viewPos) {    
    vec3 v = mat3(InvViewMatrix) * (viewPos - Light.Position.xyz);
    float d = max(max(abs(v.x), abs(v.y)), abs(v.z)); // distance along the major axis
    if (d >= PointFar) return 1.0;

    float shadow = 0.0;

    // the depth the face's projection would have stored for this distance
    float ndcZ = (PointFar + PointNear) / (PointFar - PointNear) - (2.0 * PointFar * PointNear) / ((PointFar - PointNear) * d);
    float ref = ndcZ * 0.5 + 0.5 - 0.0005; // small bias
    
    for (int i = 0; i < samples; i++) {
        shadow += texture(PointShadowMap, vec4(v + sampleOffsetDirections[i] * diskRadius, ref));
    }

    return shadow / float(samples);
}

float spotShadowFactor(vec4 sc) {
    if (sc.w <= 0.0) return 1.0;           // behind the light

    ivec3 offsetCoord;
    ivec3 offsetSize = textureSize(OffsetTex, 0);
    offsetCoord.xy = ivec2(mod(gl_FragCoord.xy, vec2(offsetSize.xy)));
    int samplesDiv2 = int(offsetSize.z);
    float sum = 0.0;

    vec4 sc_cpy = sc;
    for (int i = 0; i < 4; i++) {
        offsetCoord.z = i;
        vec4 offsets = texelFetch(OffsetTex, offsetCoord, 0) * Radius * sc_cpy.w;

        sc.xy = sc_cpy.xy + offsets.xy;
        sum += textureProj(ShadowMap, sc);
        sc.xy = sc_cpy.xy + offsets.zw;
        sum += textureProj(ShadowMap, sc);
    }
    float shadow = sum / 8.0;

    if (shadow != 1.0 && shadow != 0.0) {
        for (int i = 4; i < samplesDiv2; i++) {
            offsetCoord.z = i;
            vec4 offsets = texelFetch(OffsetTex, offsetCoord, 0) * Radius * sc_cpy.w;
            
            sc.xy = sc_cpy.xy + offsets.xy;
            sum += textureProj(ShadowMap, sc);
            sc.xy = sc_cpy.xy + offsets.zw;
            sum += textureProj(ShadowMap, sc);
        }
        shadow = sum / float(samplesDiv2 * 2.0);
    }
    
    return shadow;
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
    vec3 toLight = Light.Position.xyz - pos;
    float d = length(toLight);
    vec3 s = normalize(toLight);
    float att = 1.0 / (Light.Atten.x + Light.Atten.y * d + Light.Atten.z * d * d);
    vec3 h = normalize(v + s);
    float sDotN = max(dot(s, n), 0.0);
    float ao = texture(AoTex, TexCoords).r;
    vec3 color = Light.La * albedo * ao;
    if (sDotN > 0.0){
        float pointSf = pointShadowFactor(pos);
        vec3 diff = Light.Ld * albedo * sDotN;
        vec3 spec = Light.Ls * pow(max(dot(h, n), 0.0), shin);
        color += att * pointSf * (diff + spec);
    }

    // Spot light
    if (Spot.Enabled) {
        toLight = Spot.Position.xyz - pos;
        d = length(toLight);
        s = normalize(toLight);
        att = 1.0 / (Spot.Atten.x + Spot.Atten.y * d + Spot.Atten.z * d * d);
        h = normalize(v + s);
        float cosAng = dot(-s, normalize(Spot.Direction));
        color += Spot.La * albedo * ao;
        if (acos(cosAng) < Spot.Cutoff) {
            sDotN = max(dot(s, n), 0.0);
            float scale = pow(cosAng, Spot.Exponent);
            vec3 diff = Spot.Ld * albedo * sDotN;
            vec3 spec = Spot.Ls * pow(max(dot(h, n), 0.0), shin) * sDotN;
            float spotSf = spotShadowFactor(SpotShadowMatrix * vec4(pos, 1.0));
            color += att * scale * spotSf * (diff + spec);
        }
    }
    return color;
}

void main() {
    vec3 color = phong();
    FragColor = vec4(color, 1.0);
}