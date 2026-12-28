#version 410

in float Transp;
in float StreakT;
in float StreakX;

out vec4 FragColor;

void main() {
    vec3 rainColor = vec3(0.65, 0.75, 0.85);

    float edgeFade =
        1.0 - abs(StreakX * 2.0 - 1.0);

    float lengthFade = StreakT;

    float alpha = Transp * edgeFade * lengthFade;

    FragColor = vec4(rainColor, alpha);
}
