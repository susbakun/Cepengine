#version 410

in vec2 TexCoords;

uniform sampler2D PositionTex;
uniform sampler2D NormalTex;
uniform sampler2D NoiseTex;

const int KernelSize = 64;

uniform vec3 SampleKernel[KernelSize];
uniform mat4 ProjectionMatrix;
uniform vec2 NoiseScale; // vec2(width, height) / 4
uniform float Radius = 0.55;
uniform float Bias = 0.025;

out float AoOut;

const vec2 randScale = vec2( 800.0 / 4.0, 600.0 / 4.0 );

void main() {
    vec3 n = texture(NormalTex, TexCoords).xyz;
    if (dot(n, n) == 0.0) { AoOut = 1.0; return; }

    vec3 pos = texture(PositionTex, TexCoords).xyz;
    vec3 rnd = texture(NoiseTex, TexCoords * NoiseScale).xyz;

    // Tilt the kernel to follow the surface, and spin it by noise vector
    vec3 t = normalize(rnd - n * dot(rnd, n));
    vec3 b = cross(n, t);
    mat3 tbn = mat3(t, b, n);

    float occlusion = 0.0;
    for (int i = 0; i < KernelSize; i++) {
        vec3 samplePos = pos + tbn * SampleKernel[i] * Radius;
        
        vec4 clip = ProjectionMatrix * vec4(samplePos, 1.0);
        vec2 uv = clip.xy / clip.w * 0.5 + 0.5;

        vec3 geom = texture(PositionTex, uv).xyz;
        if (dot(geom, geom) == 0.0) continue; // sky never occludes

        // View space looks down -z, so larger z = closer to the camera
        float depthDiff = max(abs(pos.z - geom.z), 1e-5);
        float rangeCheck = smoothstep(0.0, 1.0, Radius / depthDiff);
        occlusion += (geom.z >= samplePos.z + Bias ? 1.0 : 0.0) * rangeCheck;
    }

    AoOut = 1.0 - occlusion / float(KernelSize);
}