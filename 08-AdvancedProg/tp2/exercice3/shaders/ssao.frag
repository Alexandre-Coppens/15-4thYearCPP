#version 430 core
in vec2 vUv;
uniform sampler2D uDepth;
uniform sampler2D uNormal;
uniform sampler2D uNoise;
uniform mat4 uProj;
uniform mat4 uInvProj;
uniform vec3 uSamples[32];
uniform int uKernelSize;
uniform float uRadius;
uniform float uBias;
uniform vec2 uNoiseScale;
out float fragOcclusion;

vec3 reconstructViewPos(vec2 uv, float depth) {
  vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
  vec4 view = uInvProj * clip;
  return view.xyz / view.w;
}

void main() {
  float depth = texture(uDepth, vUv).r;
  if (depth >= 0.999) {
    fragOcclusion = 0.0;
    return;
  }
  vec3 P = reconstructViewPos(vUv, depth);
  vec3 N = normalize(texture(uNormal, vUv).xyz);
  vec3 randomVec = normalize(texture(uNoise, vUv * uNoiseScale).xyz);
  // TODO : TBN, boucle samples, projetion, compare profondeur, moyenner
  fragOcclusion = 0.0;
}
