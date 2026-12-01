#version 430 core
in vec2 vUv;
uniform sampler2D uColor;
uniform sampler2D uSSAO;
uniform float uStrength;
out vec4 fragColor;
void main() {
  vec3 color = texture(uColor, vUv).rgb;
  float ao = 1.0 - texture(uSSAO, vUv).r * uStrength;
  fragColor = vec4(color * ao, 1.0);
}
