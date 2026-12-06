#version 430 core
in vec2 vUv;
uniform sampler2D uCurrent;
uniform sampler2D uHistory1;
uniform sampler2D uHistory2;
uniform sampler2D uHistory3;
uniform sampler2D uHistory4;
uniform sampler2D uHistory5;
uniform sampler2D uHistory6;
uniform sampler2D uHistory7;
uniform sampler2D uHistory8;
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
  vec3 history1 = texture(uHistory1, vUv).rgb;
  vec3 history2 = texture(uHistory2, vUv).rgb;
  vec3 history3 = texture(uHistory3, vUv).rgb;
  vec3 history4 = texture(uHistory4, vUv).rgb;
  vec3 history5 = texture(uHistory5, vUv).rgb;
  vec3 history6 = texture(uHistory6, vUv).rgb;
  vec3 history7 = texture(uHistory7, vUv).rgb;
  vec3 history8 = texture(uHistory8, vUv).rgb;
  vec3 final = mix(history8, history7, uAlpha);
   final = mix(history6, final, uAlpha);
   final = mix(history5, final, uAlpha);
   final = mix(history4, final, uAlpha);
   final = mix(history3, final, uAlpha);
   final = mix(history2, final, uAlpha);
   final = mix(history1, final, uAlpha);
   final = mix(final, current, uAlpha);
  fragColor = vec4(final, 1.0);
}
