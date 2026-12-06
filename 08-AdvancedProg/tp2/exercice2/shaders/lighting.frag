#version 430 core
in vec2 vUv;
uniform sampler2D uAlbedo;
uniform sampler2D uNormal;
uniform sampler2D uDepth;
uniform mat4 uInvProj;
uniform int uNumLights;
uniform vec3 uLightPos[16];   // view space
uniform vec3 uLightColor[16];
uniform float uLightRadius[16];
out vec4 fragColor;

float Lambert(vec3 l, vec3 n)
{
  float nl = dot(n, l);
  return max(0.0, nl);
}

vec3 reconstructViewPos(vec2 uv, float depth) {
    vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 view = uInvProj * clip;
    return view.xyz / view.w;
}

void main() {
    float depth = texture(uDepth, vUv).r;
    if (depth >= 0.999) {
        fragColor = vec4(0.05, 0.05, 0.07, 1.0);
        return;
    }
    vec3 albedo = texture(uAlbedo, vUv).rgb;
    vec3 N = normalize(texture(uNormal, vUv).xyz);
    vec3 P = reconstructViewPos(vUv, depth);
    vec3 Lo = albedo * 0.05; // ambient faible

    vec3 light = vec3(0.0);
    for (int i = 0; i < uNumLights; i++)
    {
        float dist = distance(uLightPos[i], P);
        vec3 lightNorm = uLightPos[i] - P;
        lightNorm /= dist;
        float attenuation = pow(1 - dist / uLightRadius[i], 2);
        light += uLightColor[i] * Lambert(lightNorm, N) * attenuation;
    }
    fragColor = vec4(Lo + albedo * light, 1.0);
}