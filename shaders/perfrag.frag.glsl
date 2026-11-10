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

const float bumpScale = 0.015;



vec2 findOffset(vec3 v, out float height) {
    int nSteps = int(mix(60, 10, abs(v.z)));
    float htStep = 1.0 / nSteps;
    vec2 deltaT = (v.xy * bumpScale) / (v.z * nSteps);
    float ht = 1.0;
    vec2 tc = TexCoords;
    height = texture(HeightMap, tc).r;

    while (height < ht) {
        ht -= htStep;
        tc -= deltaT;
        height = texture(HeightMap, tc).r;
    }

    return tc;
}

bool isOcculuded(float height, vec2 tc, vec3 s) {
    int nSteps = int(mix(60, 10, abs(s.z)));
    float htStep = 1.0 / nSteps;
    vec2 deltaT = (s.xy * bumpScale) / (s.z * nSteps);
    float ht = height + htStep * 0.5;

    height = texture(HeightMap, tc).r;

    while (height < ht && ht < 1.0) {
        ht += htStep;
        tc += deltaT;
        height = texture(HeightMap, tc).r;
    }

    return ht < 1.0;
}

vec3 phongModel() {
    vec3 s = normalize(LightDir);
    vec3 v = normalize(ViewDir);
    vec3 h = normalize(v + s); 

    float height = 1.0;
    vec2 tc = findOffset(v, height);
    vec3 texColor = texture(BaseTex, tc).rgb;

    vec3 n = texture(NormalMap, tc).rgb;
    n = normalize(2.0 * n - 1.0);
    if (!gl_FrontFacing) {
        n = -n;
    }

    vec3 ambient = Light.La * Material.Ka * texColor;

    vec3 diffuse = vec3(0.0);
    vec3 spec = vec3(0.0);

    float sDotN = max(dot(s, n), 0.0);

    if (sDotN > 0.0 && !isOcculuded(height, tc, s)) {
        diffuse = Light.Ld * Material.Kd * sDotN * texColor;
        spec = Light.Ls * Material.Ks * pow(max(dot(h, n), 0.0), Material.Shininess);
    }

    return ambient + diffuse + spec;
}

vec3 spotLight() {
    vec3 v = normalize(ViewDir);
    vec3 s = normalize(ObjToSpotDir);
    vec3 h = normalize(v + s);
    float cosAng = dot(-s, normalize(SpotDir));
    float angle = acos(cosAng);

    float height = 1.0;
    vec2 tc = findOffset(v, height);
    vec3 texColor = texture(BaseTex, tc).rgb;
    
    vec3 n = texture(NormalMap, tc).rgb;
    n = normalize(2.0 * n - 1.0);
    if (!gl_FrontFacing) {
        n = -n;
    }

    vec3 ambient = Spot.La * Material.Ka * texColor;

    vec3 diffuse = vec3(0.0);
    vec3 spec = vec3(0.0);
    float spotScale = 0.0;
    
    if (angle < Spot.Cutoff && !isOcculuded(height, tc, s)) {
        spotScale = pow(cosAng, Spot.Exponent);

        float sDotN = max(dot(s, n), 0.0);
        diffuse = Spot.Ld * Material.Kd * sDotN * texColor;
        
        spec = Spot.Ls * Material.Ks * pow(max(dot(h, n), 0.0), Material.Shininess) * sDotN;
    }

    return ambient + spotScale * (diffuse + spec);
}

void main() {
    vec3 color = phongModel() + spotLight();

    FragColor = vec4(color, 1.0);
}