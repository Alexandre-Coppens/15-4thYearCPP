#version 430 core
in vec2 vUv;
uniform sampler2D uColor;
uniform sampler2D uDepth;
uniform mat4 uInvProj;
uniform mat4 uInvView;
uniform mat4 uPrevViewProj;
uniform float uIntensity;
uniform int uSamples;
out vec4 fragColor;

vec3 reconstructViewPos(vec2 uv, float depth) {
  vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
  vec4 view = uInvProj * clip;
  return view.xyz / view.w;
}

void main() {
  float depth = texture(uDepth, vUv).r;
  vec3 color = texture(uColor, vUv).rgb;
  if (depth >= 0.999) {
    fragColor = vec4(color, 1.0);
    return;
  }
  // TODO : viewPos, world, prevClip -> prevUv, velocity, moyenne N echantillons
  fragColor = vec4(color, 1.0);
}
