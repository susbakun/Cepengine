#version 410

in vec3 GPosition;
in vec3 GNormal;
noperspective in vec3 GEdgeDistance;

uniform struct LightInfo {
    vec4 Position; // Light position in cam coords
    vec3 La; // Ambient Intensity    
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
} Light;



uniform struct MaterialInfo {
    vec3 K;
    float Shininess;
} Material;

uniform struct LineInfo {
  float Width;
  vec4 Color;
} Line;


out vec4 FragColor;

vec3 phongModel(vec3 pos, vec3 norm) {
    vec3 s = normalize(vec3(Light.Position) - pos);
    vec3 v = normalize(-pos);
    vec3 r = reflect(-s, norm);
    vec3 ambient = Light.La * Material.K;
    float sDotN = max(dot(s, norm), 0.0);
    vec3 diffuse = Light.Ld * Material.K * sDotN;
    vec3 spec = vec3(0.0);
    if (sDotN > 0.0)
        spec = Light.Ls * pow(max(dot(r, v), 0.0), Material.Shininess);  // Ks = 1
    return ambient + diffuse + spec;
}

void main() {
    vec4 color = vec4(phongModel(GPosition, GNormal), 1.0);

    // Find the smallest distance
    float d = min(GEdgeDistance.x, GEdgeDistance.y);
    d = min(d, GEdgeDistance.z);


    float mixVal;
    if (d < Line.Width - 1) {
        mixVal = 1.0;
    } else if (d > Line.Width + 1) {
        mixVal = 0.0;
    } else {
        float x = d - (Line.Width - 1);
        mixVal = exp2(-2.0 * (x * x));
    }

    FragColor = mix(color, Line.Color, mixVal);
}