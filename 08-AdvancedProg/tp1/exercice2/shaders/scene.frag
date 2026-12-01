#version 430 core
in vec3 vNormalView;
in vec3 vPosView;
in vec3 vColor;
uniform int uHdr;
out vec4 fragColor;

void main() {
  vec3 N = normalize(vNormalView);
  vec3 L = normalize(vec3(0.4, 0.8, 0.3));
  float ndl = max(dot(N, L), 0.0);
  float ambient = 0.18;
  float intensity = uHdr != 0 ? 4.5 : 1.0;
  vec3 col = vColor * (ambient + ndl) * intensity;
  // Extra bright spot for HDR demos
  if (uHdr != 0 && vColor.r > 0.9 && vColor.g > 0.7) {
    col *= 3.0;
  }
  fragColor = vec4(col, 1.0);
}
