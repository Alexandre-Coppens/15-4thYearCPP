#version 430 core
in vec2 vUv;
uniform sampler2D uAlbedo;
uniform sampler2D uNormal;
uniform sampler2D uDepth;
uniform mat4 uInvProj;
uniform int uNumLights;
uniform vec3 uLightPos[16];
uniform vec3 uLightColor[16];
uniform float uLightRadius[16];
out vec4 fragColor;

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
  vec3 Lo = albedo * 0.05;
  for (int i = 0; i < uNumLights; ++i) {
    vec3 Lvec = uLightPos[i] - P;
    float dist = length(Lvec);
    float r = uLightRadius[i];
    if (dist >= r) continue;
    vec3 L = Lvec / dist;
    float w = 1.0 - dist / r;
    float atten = w * w;
    float ndl = max(dot(N, L), 0.0);
    Lo += albedo * uLightColor[i] * ndl * atten;
  }
  fragColor = vec4(Lo, 1.0);
}
