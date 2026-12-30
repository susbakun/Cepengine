#version 410

in vec4 ClipSpacePos;
in vec2 TexCoords;
in vec3 ViewPos;
in mat3 TBN;


uniform sampler2D NormalMap;
uniform sampler2D ReflectTex;
uniform sampler2D RefractTex;
uniform sampler2D DuDvMap;
uniform sampler2D DepthMap;

uniform float MoveFactor;

uniform mat4 ProjectionMatrix;

uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
} Material;


out vec4 FragColor;

vec3 shade(vec3 pos, vec3 n, vec3 albedo, float shin, float specStrength);

float viewDistance(float depth) {
    float ndcZ = depth * 2.0 - 1.0;
    return ProjectionMatrix[3][2] / (ndcZ + ProjectionMatrix[2][2]);
}

const float WaveStrength = 0.03;
const float Reflectivity = 0.6;

void main() {
    vec2 ndc = (ClipSpacePos.xy / ClipSpacePos.w) / 2.0 + 0.5;
    vec2 reflectTexCoords = vec2(ndc.x, 1.0 - ndc.y);
    vec2 refractTexCoords = vec2(ndc.x, ndc.y);

    float depth = texture(DepthMap, refractTexCoords).r;
    float floorDist = viewDistance(depth);
    float surfaceDist = viewDistance(gl_FragCoord.z);
    float waterDepth = floorDist - surfaceDist;

    float shoreFade = clamp(waterDepth / 1.0, 0.0, 1.0);

    vec2 distortedTexCoords = texture(DuDvMap, vec2(TexCoords.x + MoveFactor, TexCoords.y)).rg * 0.1;
	distortedTexCoords = TexCoords + vec2(distortedTexCoords.x, distortedTexCoords.y + MoveFactor);
	vec2 totalDistortion = (texture(DuDvMap, distortedTexCoords).rg * 2.0 - 1.0) * WaveStrength * shoreFade;


    reflectTexCoords += totalDistortion;
    reflectTexCoords = clamp(reflectTexCoords, 0.001, 0.999);

    refractTexCoords += totalDistortion;
    refractTexCoords = clamp(refractTexCoords, 0.001, 0.999);


    vec4 reflect = texture(ReflectTex, reflectTexCoords);
    vec4 refract = texture(RefractTex, refractTexCoords);

    vec3 normal = texture(NormalMap, distortedTexCoords).rgb;
    normal = normal * 2.0 - 1.0;
    normal = normalize(TBN * normal);

    vec3 v = normalize(-ViewPos);
    float refractiveFactor = pow(max(dot(v, normal * 0.5), 0.0), Reflectivity);


    vec3 water = mix(reflect.rgb, refract.rgb, refractiveFactor);
    water = mix(water, vec3(0.0, 0.3, 0.5), 0.2);

    vec3 glints = shade(ViewPos, normal, vec3(0.0), Material.Shininess, 0.5) * shoreFade; // shininess, strength

    vec4 final = vec4(water + glints, 1.0);

    float edge = clamp(waterDepth / 0.3, 0.0, 1.0);
    FragColor = mix(texture(RefractTex, ndc), final, edge);
}
