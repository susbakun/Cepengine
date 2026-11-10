#version 410

in vec3 ReflectDir; // The direction of the reflected ray

uniform samplerCube CubeMapTex;
uniform float ReflectFactor; // Amount of reflection
uniform vec4 MaterialColor; // Color of the object

out vec4 FragColor;

void main() {
    vec4 cubeMapColor = texture(CubeMapTex, normalize(ReflectDir));
    FragColor = mix(MaterialColor, cubeMapColor, ReflectFactor);
}