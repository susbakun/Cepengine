#version 410

in vec3 LightDir; // Tangent space
in vec3 ObjToSpotDir; // Tangent space
in vec3 SpotDir; // Tangent space
in vec3 ViewDir; // Tangent space
in vec2 TexCoords;

uniform sampler2D BaseTex;
uniform sampler2D NormalMap;
uniform sampler2D HeightMap;

uniform float Threshold;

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

vec3 phongModel(vec3 n) {
    // ambient
    vec3 ambient = Light.La * Material.Ka;
    
    // Diffuse
    vec3 s = normalize(LightDir);

    float sDotN = max(dot(s, n), 0.0);
    vec3 diffuse = Light.Ld * Material.Kd * sDotN;

    // Specular
    vec3 v = normalize(ViewDir);
    vec3 h = normalize(v + s); 
    vec3 spec = Light.Ls * Material.Ks * pow(max(dot(h, n), 0.0), Material.Shininess) * sDotN;

    return ambient + diffuse + spec;
}

vec3 spotLight(vec3 n) {
    // ambient
    vec3 ambient = Spot.La * Material.Ka;

    vec3 diffuse = vec3(0.0);
    vec3 spec = vec3(0.0);
    float spotScale = 0.0;

    vec3 s = normalize(ObjToSpotDir);

    float cosAng = dot(-s, normalize(SpotDir));
    float angle = acos(cosAng);
    if (angle < Spot.Cutoff) {
        spotScale = pow(cosAng, Spot.Exponent);

        // Diffuse
        float sDotN = max(dot(s, n), 0.0);
        diffuse = Spot.Ld * Material.Kd * sDotN;

        // Specular
        vec3 v = normalize(ViewDir);
        vec3 h = normalize(v + s);
        spec = Spot.Ls * Material.Ks * pow(max(dot(h, n), 0.0), Material.Shininess) * sDotN;
    }

    return ambient + spotScale * (diffuse + spec);
}

void main() {
    vec3 v = normalize(ViewDir);
    float bumpScale = 0.015;
    float height = texture(HeightMap, TexCoords).r;
    vec2 delta = v.xy * bumpScale * height / v.z;
    vec2 tc = TexCoords - delta;
    vec3 albedo = texture(BaseTex, tc).rgb;

    vec3 norm = texture(NormalMap, tc).rgb;
    norm = normalize(2.0 * norm - 1.0);

    vec3 color;
    if (gl_FrontFacing) {
        color = phongModel(norm) + spotLight(norm);
    } else{
        color = phongModel(-norm) + spotLight(-norm);
    }

    FragColor = vec4(albedo * color, 1.0);
}