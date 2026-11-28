#version 410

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


noperspective in vec3 EdgeDistance;
in vec3 Normal;
in vec4 Position;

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


float edgeMix()
{
    // Find the smallest distance
    float d = min( min( EdgeDistance.x, EdgeDistance.y ), EdgeDistance.z );

    if( d < Line.Width - 1 ) {
        return 1.0;
    } else if( d > Line.Width + 1 ) {
        return 0.0;
    } else {
        float x = d - (Line.Width - 1);
        return exp2(-2.0 * (x*x));
    }
}

void main()
{
    float mixVal = edgeMix();
    vec4 color = vec4( phongModel( Position.xyz, Normal ), 1.0);
    color = pow( color, vec4(1.0/2.2) );
    FragColor = mix( color, Line.Color, mixVal );
}