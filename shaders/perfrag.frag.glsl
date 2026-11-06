#version 410

in vec4 Position;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D Tex1;

uniform struct LightInfo {
    vec4 Position; // Light position in cam coords
    vec3 La; // Ambient Intensity    
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
} Light;


uniform struct SpotLightInfo {
    vec4 Position; // Position in cam coords
    vec3 La; // Ambient Intensity
    vec3 Ld; // Diffuse Intensity
    vec3 Ls; // Specular Intensity
    vec3 Direction; // Direction of the spotlight in cam coords
    float Exponent; // Attenuation
    float Cutoff; // Cutoff angle (between 0 and pi / 2)
} Spot;


uniform struct MaterialInfo {
    vec3 Ka; // Ambient refelectivity
    vec3 Kd; // Diffuse reflectivity
    vec3 Ks; // Specular reflectivity
    float Shininess; // Specular shininess factor
} Material;


out vec4 FragColor;

vec3 phongModel() {
    // ambient
    vec3 ambient = Light.La * Material.Ka;
    
    // Diffuse
    vec3 s;
    // check if the provided Light.Position is a direction or a position
    // and set s correspondingly
    if (Light.Position.w == 0.0) {
        s = normalize(Light.Position.xyz);
    } else {
        s  = normalize(vec3(Light.Position - Position));
    }

    float sDotN = max(dot(s, Normal), 0.0);
    vec3 diffuse = Light.Ld * Material.Kd * sDotN;

    // Specular
    vec3 v = normalize(-Position.xyz);
    vec3 h = normalize(v + s); 
    vec3 spec = Light.Ls * Material.Ks * pow(max(dot(h, Normal), 0.0), Material.Shininess) * sDotN;

    return ambient + diffuse + spec;
}

vec3 spotLight() {
    // ambient
    vec3 ambient = Spot.La * Material.Ka;

    vec3 diffuse = vec3(0.0);
    vec3 spec = vec3(0.0);
    float spotScale = 0.0;

    vec3 s = normalize(vec3(Spot.Position - Position));

    float cosAng = dot(-s, normalize(Spot.Direction));
    float angle = acos(cosAng);
    if (angle < Spot.Cutoff) {
        spotScale = pow(cosAng, Spot.Exponent);

        // Diffuse
        float sDotN = max(dot(s, Normal), 0.0);
        diffuse = Spot.Ld * Material.Kd * sDotN;

        // Specular
        vec3 v = normalize(-Position.xyz);
        vec3 h = normalize(v + s);
        spec = Spot.Ls * Material.Ks * pow(max(dot(h, Normal), 0.0), Material.Shininess) * sDotN;
    }

    return ambient + spotScale * (diffuse + spec);
}

void main() {
    vec3 texColor = texture(Tex1, TexCoords).rgb;
    vec3 color = phongModel() + spotLight();
    FragColor = vec4(texColor * color, 1.0);
}