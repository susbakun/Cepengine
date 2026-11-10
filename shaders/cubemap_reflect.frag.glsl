#version 410

in vec3 ReflectDir; // The direction of the reflected ray
in vec3 RefractDir; // The direction of the refracted ray

uniform samplerCube CubeMapTex;

uniform struct MaterialInfo {
    float Etha; // Ratio of the indices of refraction
    float ReflectionFactor; // Percentage of reflected light
} Material;

out vec4 FragColor;

void main() {
    vec4 reflectColor = texture(CubeMapTex, normalize(ReflectDir));
    vec4 refractColor = texture(CubeMapTex, normalize(RefractDir));

    FragColor = mix(refractColor, reflectColor, Material.ReflectionFactor);
}