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

void main() {
    if (ParticleAge < 0.0 || ParticleAge > ParticleLifetime) {
        // not born yet, or dead: sit at the emitter and wait or respawn
        Position = Emitter;
        Velocity = ParticleInitialVel;
        Age = (ParticleAge < 0.0) ? ParticleAge + DeltaT 
                                : (ParticleAge - ParticleLifetime) + DeltaT;
    } else {
        Position = ParticlePosition + ParticleVelocity * DeltaT;
        Velocity = ParticleVelocity + Accel * DeltaT;
        Age = ParticleAge + DeltaT;
    }

}