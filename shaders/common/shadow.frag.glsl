#version 410

uniform sampler2D AoTex;
uniform sampler2DShadow SpotShadowMap;
uniform sampler3D OffsetTex;
uniform samplerCubeArrayShadow PointShadowMap;

uniform mat4 InvViewMatrix;
uniform float PointNear;
uniform float PointFar;
uniform float Radius;
uniform mat4 SpotShadowMatrix;


// Point Light
const vec3 sampleOffsetDirections[20] = vec3[]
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



float ambientOcclusion() {
    return texture(AoTex, gl_FragCoord.xy / vec2(textureSize(AoTex, 0))).r;   // screen coordinates
}

float pointShadow(int light, vec3 lightPos, vec3 viewPos) {    
    vec3 v = mat3(InvViewMatrix) * (viewPos - lightPos);
    float d = max(max(abs(v.x), abs(v.y)), abs(v.z)); // distance along the major axis
    if (d >= PointFar) return 1.0;

    float shadow = 0.0;

    // the depth the face's projection would have stored for this distance
    float ndcZ = (PointFar + PointNear) / (PointFar - PointNear) - (2.0 * PointFar * PointNear) / ((PointFar - PointNear) * d);
    float ref = ndcZ * 0.5 + 0.5 - 0.0005; // small bias
    
    for (int i = 0; i < samples; i++) {
        shadow += texture(PointShadowMap, vec4(v + sampleOffsetDirections[i] * diskRadius, float(light)), ref);
    }

    return shadow / float(samples);
}

float spotShadow(vec3 pos) {
    vec4 sc = SpotShadowMatrix * vec4(pos, 1.0);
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
        sum += textureProj(SpotShadowMap, sc);
        sc.xy = sc_cpy.xy + offsets.zw;
        sum += textureProj(SpotShadowMap, sc);
    }
    float shadow = sum / 8.0;

    if (shadow != 1.0 && shadow != 0.0) {
        for (int i = 4; i < samplesDiv2; i++) {
            offsetCoord.z = i;
            vec4 offsets = texelFetch(OffsetTex, offsetCoord, 0) * Radius * sc_cpy.w;
            
            sc.xy = sc_cpy.xy + offsets.xy;
            sum += textureProj(SpotShadowMap, sc);
            sc.xy = sc_cpy.xy + offsets.zw;
            sum += textureProj(SpotShadowMap, sc);
        }
        shadow = sum / float(samplesDiv2 * 2.0);
    }
    
    return shadow;
}
