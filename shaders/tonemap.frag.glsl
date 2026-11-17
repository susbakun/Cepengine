#version 410

in vec2 TexCoords;

uniform int MaxLevel;
uniform sampler2D LogLumTex;
uniform sampler2D RenderTex;

uniform sampler2D BlurTex;

uniform mat3 rgb2xyz = mat3( 
  0.4124564, 0.2126729, 0.0193339,
  0.3575761, 0.7151522, 0.1191920,
  0.1804375, 0.0721750, 0.9503041 );

uniform mat3 xyz2rgb = mat3(
  3.2404542, -0.9692660, 0.0556434,
  -1.5371385, 1.8760108, -0.2040259,
  -0.4985314, 0.0415560, 1.0572252 );

uniform float Exposure = 0.18;
uniform float White = 0.928;


out vec4 FragColor;


void main() {
    // Retrieve the high-res color from texture
    vec4 color = texture(RenderTex, TexCoords);

    // Convert to XYZ
    vec3 xyzCol = rgb2xyz * vec3(color);

    // Convert to xyY
    float xyzSum = xyzCol.x + xyzCol.y + xyzCol.z;
    // gaurd againt zero-division
    if (xyzSum <= 0.0) { FragColor = vec4(0.0, 0.0, 0.0, 1.0); return; }

    vec3 xyYCol = vec3(xyzCol.x / xyzSum, xyzCol.y / xyzSum, xyzCol.y);

    float AveLum = exp(textureLod(LogLumTex, vec2(0.5), float(MaxLevel)).r);

    // Apply the tone mapping operation to the luminance (xyYCol.z or xyzCol.y)
    float L = (Exposure * xyYCol.z) / AveLum;
    L = (L * (1 + L / (White * White))) / (1 + L);

    float chromaY = max(xyYCol.y, 1e-6);

    // Using the new luminance, convert back to XYZ
    xyzCol.x = (L * xyYCol.x) / chromaY;
    xyzCol.y = L;
    xyzCol.z = (L * (1 - xyYCol.x - xyYCol.y)) / chromaY;

    vec3 toneMapColor = vec3(xyz2rgb * xyzCol);

    vec3 blurTex = texture(BlurTex, TexCoords).rgb;

    // Gamma correction
    vec3 finalColor = pow(toneMapColor + blurTex, vec3(1.0 / 2.2));

    FragColor = vec4(finalColor, 1.0);
}