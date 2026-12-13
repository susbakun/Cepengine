#version 410

layout (location = 0) in vec3 ParticlePosition;
layout (location = 1) in vec3 ParticleVelocity;
layout (location = 2) in float ParticleAge;
layout (location = 4) in vec3 ParticleInitialVel;

out vec3 Position;
out vec3 Velocity;
out float Age;

uniform float DeltaT;
uniform float ParticleLifetime;
uniform vec3 Accel = vec3(0.0, -0.5, 0.0);
uniform vec3 Emitter = vec3(0.0);
uniform float SpawnRadius = 0.0;

const float PI = 3.14159265359;

float hash(float n) { return fract(sin(n) * 43758.5453); }

vec3 randomSpawnOffset(float id) {
    float a = 2.0 * PI * hash(id * 1.37 + 0.11);
    float r = sqrt(hash(id * 2.71 + 0.23)) * SpawnRadius;
    return vec3(r * cos(a), 0.0, r * sin(a));
}

void main() {
    if (ParticleAge < 0.0 || ParticleAge > ParticleLifetime) {
        // not born yet, or dead: sit at the emitter and wait or respawn
        Position = Emitter + randomSpawnOffset(float(gl_VertexID));
        Velocity = ParticleInitialVel;
        Age = (ParticleAge < 0.0) ? ParticleAge + DeltaT 
                                : (ParticleAge - ParticleLifetime) + DeltaT;
    } else {
        Position = ParticlePosition + ParticleVelocity * DeltaT;
        Velocity = ParticleVelocity + Accel * DeltaT;
        Age = ParticleAge + DeltaT;
    }

}