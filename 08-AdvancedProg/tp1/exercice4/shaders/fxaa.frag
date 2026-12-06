#version 430 core
in vec2 vUv;
uniform sampler2D uColor;
uniform vec2 uInvResolution;
out vec4 fragColor;

float luma(vec2 uv) {
  vec3 c = texture(uColor, uv).rgb;
  return dot(c, vec3(0.299, 0.587, 0.114));
}

void main() {
  vec3 rgbM = texture(uColor, vUv).rgb;

  // TODO : luminances voisines, contraste, direction, reechantillonnage
  float middleL = luma(vUv);
  float leftL  = luma(vUv + vec2(-1, 0) * uInvResolution);
  float rightL = luma(vUv + vec2( 1, 0) * uInvResolution);
  float upL    = luma(vUv + vec2(0, -1) * uInvResolution);
  float downL  = luma(vUv + vec2(0,  1) * uInvResolution);
  
  float maxContrast = max(max(max(max(middleL, leftL), rightL), upL), downL);
  float minContrast = min(min(min(min(middleL, leftL), rightL), upL), downL);
  float contrast = maxContrast - minContrast;
  if(contrast < 0.1){
    fragColor = vec4(rgbM, 1.0);
    return;
  }
  
  vec2 dir = vec2(leftL - rightL, downL - upL) * 2;
  vec2 pixelDir = dir * uInvResolution;
  
  vec3 rgbMin = texture(uColor, vUv - pixelDir).rgb;
  vec3 rgbMax = texture(uColor, vUv + pixelDir).rgb;
  
  fragColor = vec4((rgbMin + rgbMax + rgbM) / 3, 1.0);
}
