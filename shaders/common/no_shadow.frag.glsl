#version 410

float ambientOcclusion() { return 1.0;}
float pointShadow(int light, vec3 lightPos, vec3 viewPos) {return 1.0;}
float spotShadow(vec3 pos) {return 1.0;}