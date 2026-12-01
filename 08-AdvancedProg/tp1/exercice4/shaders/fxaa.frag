#version 430 core
in vec2 vUv;
uniform sampler2D uColor;
uniform vec2 uInvResolution;
out vec4 fragColor;

float luma(vec3 c) {
  return dot(c, vec3(0.299, 0.587, 0.114));
}

void main() {
  vec3 rgbM = texture(uColor, vUv).rgb;
  // TODO : luminances voisines, contraste, direction, reechantillonnage
  fragColor = vec4(rgbM, 1.0);
}
