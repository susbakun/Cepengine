#version 410

layout (location = 0) in vec3 ParticlePosition;
layout (location = 1) in vec3 ParticleVelocity;
layout (location = 2) in float ParticleAge;
layout (location = 3) in vec2 ParticleRotation;
layout (location = 4) in vec3 ParticleInitialVelocity;

uniform float DeltaT;
uniform float ParticleLifetime;
uniform vec3 Accel = vec3(0.0, -0.5, 0.0);
uniform vec3 Emitter = vec3(0.0);
uniform sampler1D RandomTex;
uniform float SpawnRadius = 0.5;


out vec3 Position;
out vec3 Velocity;
out float Age;
out vec2 Rotation;
uniform float MaxSpinSpeed = 2.0;   // radians per second

const float PI = 3.14159265359;

float hash(float n) { return fract(sin(n) * 43758.5453); }

// A random point inside a sphere around the emitter
vec3 randomSpawnOffset(float id) {
    float theta = 2.0 * PI * hash(id * 1.37 + 0.11);
    float z     = 2.0 * hash(id * 2.71 + 0.23) - 1.0;
    float r     = pow(hash(id * 3.14 + 0.37), 1.0 / 3.0) * SpawnRadius;
    float s     = sqrt(1.0 - z * z);
    return r * vec3(s * cos(theta), z, s * sin(theta));
}

void main() {
    if (ParticleAge < 0.0 || ParticleAge > ParticleLifetime) {
        // not born yet, or dead: sit at the emitter and wait or respawn
        Position = Emitter + randomSpawnOffset(float(gl_VertexID));
        Velocity = ParticleInitialVelocity;
        Age = (ParticleAge < 0.0) ? ParticleAge + DeltaT 
                                : (ParticleAge - ParticleLifetime) + DeltaT;
        Rotation = vec2(0.0, mix(-MaxSpinSpeed, MaxSpinSpeed, hash(float(gl_VertexID))));
    } else {
        Position = ParticlePosition + ParticleVelocity * DeltaT;
        Velocity = ParticleVelocity + Accel * DeltaT;
        Age = ParticleAge + DeltaT;
        Rotation.x = mod( ParticleRotation.x + ParticleRotation.y * DeltaT, 2.0 * PI );
        Rotation.y = ParticleRotation.y;
    }
}