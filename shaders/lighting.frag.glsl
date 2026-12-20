#version 410

in vec2 TexCoords;

uniform sampler2D PositionTex;
uniform sampler2D NormalTex;
uniform sampler2D ColorTex;


vec3 shade(vec3 pos, vec3 n, vec3 albedo, float shin);

out vec4 FragColor;

void main() {
    vec3 pos    = texture(PositionTex, TexCoords).xyz;
    vec3 n = texture(NormalTex, TexCoords).xyz;
    if (dot(n, n) == 0.0) discard;      // empty pixel: keep the skybox
    vec4 c      = texture(ColorTex, TexCoords);
    vec3 albedo = c.rgb;
    float shin  = c.a;
    
    vec3 color = shade(pos, n, albedo, shin);

    FragColor = vec4(color, 1.0);
}