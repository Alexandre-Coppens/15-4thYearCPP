#version 430 core
in vec2 vUv;
uniform sampler2D uSSAO;
out float fragOcclusion;
void main() {
  vec2 texel = 1.0 / vec2(textureSize(uSSAO, 0));
  float result = 0.0;
  for (int x = -1; x <= 1; ++x)
    for (int y = -1; y <= 1; ++y)
      result += texture(uSSAO, vUv + vec2(x, y) * texel).r;
  fragOcclusion = result / 9.0;
}
