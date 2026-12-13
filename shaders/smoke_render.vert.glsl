#version 410

layout (location = 0) in vec3 VertexPosition;   // quad corner
layout (location = 2) in vec2 VertexTextures;
layout (location = 4) in vec3 ParticlePosition; // per instance
layout (location = 5) in float ParticleAge;     // per instance


uniform float ParticleLifetime;
uniform mat4 ModelViewMatrix;
uniform mat4 ProjectionMatrix;
uniform float MinParticleSize = 0.1;     // Minimum size
uniform float MaxParticleSize = 2.5;     // Maximum size

out float Transp;
out vec2 TexCoords;


void main() {
    Transp = 0.0;
    vec4 posCam = ModelViewMatrix * vec4(ParticlePosition, 1.0);
    if (ParticleAge >= 0.0) {
        float agePct = ParticleAge / ParticleLifetime;
        Transp = clamp(1.0 - agePct, 0.0, 1.0);
        posCam.xyz = 
            (ModelViewMatrix * vec4(ParticlePosition, 1.0)).xyz +
            VertexPosition * mix(MinParticleSize, MaxParticleSize, agePct);
    }
    TexCoords = VertexTextures;
    gl_Position = ProjectionMatrix * posCam;
}