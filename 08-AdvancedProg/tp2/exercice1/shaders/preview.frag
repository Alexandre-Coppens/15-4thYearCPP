#version 430 core
in vec2 vUv;
uniform sampler2D uAlbedo;
uniform sampler2D uNormal;
uniform sampler2D uDepth;
uniform int uMode; // 0 albedo, 1 normal, 2 depth
uniform float uNear;
uniform float uFar;
out vec4 fragColor;

float linearize(float z) {
  float zndc = z * 2.0 - 1.0;
  return (2.0 * uNear * uFar) / (uFar + uNear - zndc * (uFar - uNear));
}

void main() {
  if (uMode == 0) {
    fragColor = vec4(texture(uAlbedo, vUv).rgb, 1.0);
  } else if (uMode == 1) {
    vec3 n = texture(uNormal, vUv).xyz * 0.5 + 0.5;
    fragColor = vec4(n, 1.0);
  } else {
    float d = texture(uDepth, vUv).r;
    float lin = linearize(d) / uFar;
    fragColor = vec4(vec3(lin), 1.0);
  }
}
