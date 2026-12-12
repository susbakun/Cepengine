#version 410

layout (location = 0) in vec3 VertexPosition;
layout (location = 1) in vec3 VertexVelocity;
layout (location = 2) in float VertexAge;
layout (location = 3) in vec3 VertexInitialVelocity;

out vec3 Position;
out vec3 Velocity;
out float Age;

uniform float DeltaT;
uniform float ParticleLifetime;
uniform vec3 Accel = vec3(0.0, -0.5, 0.0);
uniform vec3 Emitter = vec3(0.0);

void main() {
    if (VertexAge < 0.0 || VertexAge > ParticleLifetime) {
        // not born yet, or dead: sit at the emitter and wait or respawn
        Position = Emitter;
        Velocity = VertexInitialVelocity;
        Age = (VertexAge < 0.0) ? VertexAge + DeltaT 
                                : (VertexAge - ParticleLifetime) + DeltaT;
    } else {
        Position = VertexPosition + VertexVelocity * DeltaT;
        Velocity = VertexVelocity + Accel * DeltaT;
        Age = VertexAge + DeltaT;
    }
}