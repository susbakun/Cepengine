#version 410

layout (location = 0) in vec3 VertexPosition;     // quad corner, from the Mesh
layout (location = 2) in vec2 VertexTextures;
layout (location = 4) in vec3 VertexInitVel;      // per instance
layout (location = 5) in float VertexBirthTime;   // per instance


out float Transp; // Transparency of the particle
out vec2 TexCoords; // Texture coordinate


uniform float Time;                             // Animation time
uniform vec3 Gravity = vec3(0.5, -0.05, 0.0);   // Gravity vector in world coordinates
uniform float ParticleLifetime;                 // Max particle lifetime
uniform float ParticleSize = 1.0;               // Particle size
uniform vec3 EmitterPos;                        // Emitter position in world coordinates

// Transformation matrices
uniform mat4 ModelViewMatrix;
uniform mat4 ProjectionMatrix;


void main() {
    vec3 cameraPos;
    float t = Time - VertexBirthTime;
    if (t >= 0.0 && t < ParticleLifetime) {
        vec3 pos = EmitterPos + VertexInitVel * t + Gravity * t * t;
        cameraPos = (ModelViewMatrix * vec4(pos, 1.0)).xyz + (VertexPosition * ParticleSize);
        Transp = mix(1, 0, t / ParticleLifetime);
    } else {
        // Particle doesn't exist, draw fully transparent
        cameraPos = vec3(0.0);
        Transp = 0.0;
    }

    TexCoords = VertexTextures;

    gl_Position = ProjectionMatrix * vec4(cameraPos, 1.0);
}