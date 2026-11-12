#version 410

in vec3 ReflectDir; // The direction of the reflected ray
in vec3 RefractDir; // The direction of the refracted ray

in float CosTheta; // v.n

uniform samplerCube CubeMapTex;

uniform struct MaterialInfo {
    float Eta; // Ratio of the indices of refraction
} Material;

out vec4 FragColor;


float fresnelSchlick(float F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - CosTheta, 0.0, 1.0), 5.0);
}

void main() {
    vec4 reflectColor = texture(CubeMapTex, normalize(ReflectDir));
    vec4 refractColor = texture(CubeMapTex, normalize(RefractDir));

    // 3. Fresnel: Determines the percentage split
    float F0 = pow((1.0 - Material.Eta) / (1.0 + Material.Eta), 2.0);
    float F = fresnelSchlick(F0);

    FragColor = mix(refractColor, reflectColor, F);
}