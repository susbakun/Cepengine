#version 410

in vec4 ClipSpacePos;
in vec2 TexCoords;
in vec3 ToCameraVector;
in vec3 Normal;


uniform sampler2D ReflectTex;
uniform sampler2D RefractTex;
uniform sampler2D DuDvMap;

uniform float MoveFactor;

out vec4 FragColor;

const float WaveStrength = 0.03;

void main() {
    vec2 ndc = (ClipSpacePos.xy / ClipSpacePos.w) / 2.0 + 0.5;
    vec2 reflectTexCoords = vec2(ndc.x, 1.0 - ndc.y);
    vec2 refractTexCoords = vec2(ndc.x, ndc.y);

    vec2 distortion1 = (texture(DuDvMap, vec2(TexCoords.x + MoveFactor, TexCoords.y)).rg * 2.0 - 1.0) * WaveStrength;
    vec2 distortion2 = (texture(DuDvMap, vec2(1.0 - TexCoords.x + MoveFactor, TexCoords.y + MoveFactor)).rg * 2.0 - 1.0) * WaveStrength;
    vec2 totalDistortion = distortion1 + distortion2;

    reflectTexCoords += totalDistortion;
    reflectTexCoords = clamp(reflectTexCoords, 0.001, 0.999);

    refractTexCoords += totalDistortion;
    refractTexCoords = clamp(refractTexCoords, 0.001, 0.999);


    vec4 reflect = texture(ReflectTex, reflectTexCoords);
    vec4 refract = texture(RefractTex, refractTexCoords);

    vec3 viewVector = normalize(ToCameraVector);
    float refractiveFactor = dot(viewVector, Normal);
    refractiveFactor = pow(refractiveFactor, 2.0);

    FragColor = mix(reflect, refract, refractiveFactor);
    FragColor = mix(FragColor, vec4(0.0, 0.3, 0.5, 1.0), 0.2);
}
