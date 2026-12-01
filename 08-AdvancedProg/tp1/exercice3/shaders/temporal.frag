#version 430 core
in vec2 vUv;
uniform sampler2D uCurrent;
uniform sampler2D uHistory;
uniform float uAlpha; // poids de l'image courante (1 = pas de flou)
uniform int uHasHistory;
out vec4 fragColor;

void main() {
  vec3 current = texture(uCurrent, vUv).rgb;
  if (uHasHistory == 0) {
    fragColor = vec4(current, 1.0);
    return;
  }
  // DONE : O = mix(history, current, uAlpha)
  vec3 history = texture(uHistory, vUv).rgb;
  vec3 final = mix(history, current, uAlpha);
  fragColor = vec4(final, 1.0);
}
