#version 430 core
in vec2 vUv;
uniform sampler2D uColor;
uniform float uExposure;
uniform int uOperator; // 0 reinhard, 1 filmic/aces, 2 none (clip)
out vec4 fragColor;

vec3 reinhard(vec3 c) {
  // TODO
  return c;
}

vec3 aces(vec3 x) {
  // TODO approximation Narkowicz
  return x;
}

void main() {
  vec3 hdr = texture(uColor, vUv).rgb * uExposure;
  vec3 mapped = hdr;
  if (uOperator == 0) mapped = reinhard(hdr);
  else if (uOperator == 1) mapped = aces(hdr);
  else mapped = clamp(hdr, 0.0, 1.0);
  // TODO : gamma 1/2.2
  fragColor = vec4(mapped, 1.0);
}
