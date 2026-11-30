#version 410

layout (vertices = 16) out;

uniform int MinTessLevel;
uniform int MaxTessLevel;
uniform float MinDepth;
uniform float MaxDepth;

uniform mat4 ModelViewMatrix;


void main() {
    // Position in camera coordinates
    vec4 p = ModelViewMatrix * gl_in[gl_InvocationID].gl_Position;

    float depth = clamp((abs(p.z) - MinDepth) / (MaxDepth - MinDepth), 0.0, 1.0);
    float tessLevel = mix(MaxTessLevel, MinDepth, depth);

    gl_TessLevelOuter[0] = float(tessLevel);
    gl_TessLevelOuter[1] = float(tessLevel);
    gl_TessLevelOuter[2] = float(tessLevel);
    gl_TessLevelOuter[3] = float(tessLevel);

    gl_TessLevelInner[0] = float(tessLevel);
    gl_TessLevelInner[1] = float(tessLevel);

    // Pass along the vertex position unmodified
    gl_out[gl_InvocationID].gl_Position = gl_in[gl_InvocationID].gl_Position;
}