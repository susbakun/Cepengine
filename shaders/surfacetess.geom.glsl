#version 410

layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;

out vec4 Position;
out vec3 Normal;
noperspective out vec3 EdgeDistance;

in vec4 TEPosition[];
in vec3 TENormal[];


uniform mat4 ViewportMatrix;

void main() {
    vec2 p0 = vec2(ViewportMatrix * (gl_in[0].gl_Position / gl_in[0].gl_Position.w));
    vec2 p1 = vec2(ViewportMatrix * (gl_in[1].gl_Position / gl_in[1].gl_Position.w));
    vec2 p2 = vec2(ViewportMatrix * (gl_in[2].gl_Position / gl_in[2].gl_Position.w));

    float a = length(p1 - p2);
    float b = length(p2 - p0);
    float c = length(p1 - p0);
    float alpha = acos((b*b + c*c - a*a) / (2.0 * b * c));
    float beta = acos((a*a + c*c - b*b) / (2.0 * a * c));
    float ha = abs(c * sin(beta));
    float hb = abs(c * sin(alpha));
    float hc = abs(a * sin(beta));

    EdgeDistance = vec3(ha, 0.0, 0.0);
    Position = TEPosition[0];
    Normal = TENormal[0];
    gl_Position = gl_in[0].gl_Position;
    EmitVertex();

    EdgeDistance = vec3(0.0, hb, 0.0);
    Position = TEPosition[1];
    Normal = TENormal[1];
    gl_Position = gl_in[1].gl_Position;
    EmitVertex();

    EdgeDistance = vec3(0.0, 0.0, hc);
    Position = TEPosition[2];
    Normal = TENormal[2];
    gl_Position = gl_in[2].gl_Position;
    EmitVertex();

    EndPrimitive();
}