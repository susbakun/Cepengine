#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 4) in vec3 ParticlePosition;
layout (location = 5) in float ParticleAge;
layout (location = 7) in vec3 ParticleVelocity;

uniform mat4 ModelViewMatrix;
uniform mat4 ProjectionMatrix;
uniform vec3 CameraPosition;

out float StreakT;
out float Transp;
out float StreakX;

float hash(float n) {
    return fract(sin(n) * 43758.5453);
}

void main() {
    float random = hash(float(gl_InstanceID));

    float streakLength = mix(0.15, 0.5, random);
    float opacity = mix(0.2, 0.6, random);
    float width = 0.015;

    float dist = distance(ParticlePosition.xz, CameraPosition.xz);

    float nearFade = smoothstep(0.5, 2.0, dist);
    float farFade = 1.0 - smoothstep(15.0, 20.0, dist);

    vec3 posCam =
        (ModelViewMatrix * vec4(ParticlePosition, 1.0)).xyz;

    vec3 velocityCam =
        mat3(ModelViewMatrix) * ParticleVelocity;

    vec3 direction = normalize(velocityCam);

    // Perpendicular to the streak, facing the camera.
    vec3 right = normalize(
        cross(direction, vec3(0.0, 0.0, 1.0))
    );

    vec3 position = posCam
                  + direction * VertexPosition.y * streakLength
                  + right * VertexPosition.x * width;

    Transp = 0.0;

    if (ParticleAge >= 0.0) {
        Transp = opacity * nearFade * farFade;
    }

    StreakT = VertexPosition.y + 0.5;
    StreakX = VertexPosition.x + 0.5;

    gl_Position = ProjectionMatrix * vec4(position, 1.0);
}
