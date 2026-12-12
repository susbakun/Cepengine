#version 410

layout (location = 0) in vec3 VertexPosition;   // quad corner
layout (location = 1) in vec3 VertexNormal;   // quad corner
layout (location = 2) in vec2 VertexTextures;
layout (location = 4) in vec3 ParticlePosition; // per instance
layout (location = 5) in float ParticleAge;     // per instance
layout (location = 6) in vec2 ParticleRotation;


uniform float ParticleLifetime;
uniform float ParticleSize;
uniform mat4 ModelViewMatrix;
uniform mat4 ProjectionMatrix;


out vec3 Position;
out vec3 Normal;


void main() {
    if (ParticleAge < 0.0) {
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
        return;
    }

    float cs = cos(ParticleRotation.x);
    float sn = sin(ParticleRotation.x);
    
    mat4 rotationAndTranslation = mat4(
        1.0, 0.0, 0.0, 0.0,
        0.0, cs, sn, 0.0,
        0.0, -sn, cs, 0.0,
        ParticlePosition.x, ParticlePosition.y, ParticlePosition.z, 1.0
    );

    mat4 m = ModelViewMatrix * rotationAndTranslation;
    vec4 pos = m * vec4(VertexPosition, 1.0);

    Position = pos.xyz;
    Normal = normalize(mat3(m) * VertexNormal);

    gl_Position = ProjectionMatrix * pos;
}