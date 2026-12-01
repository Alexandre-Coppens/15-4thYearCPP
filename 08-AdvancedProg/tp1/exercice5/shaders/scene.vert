#version 430 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;

out vec3 vNormalView;
out vec3 vPosView;
out vec3 vColor;

void main() {
  float spin = uTime * 0.8;
  mat3 rotY = mat3(
      cos(spin), 0.0, sin(spin),
      0.0, 1.0, 0.0,
      -sin(spin), 0.0, cos(spin));
  // Rotate only the raised cubes (y > 0.2), keep the floor fixed.
  vec3 pos = aPos;
  vec3 nrm = aNormal;
  if (aPos.y > 0.2) {
    pos = rotY * aPos;
    nrm = rotY * aNormal;
  }
  vec4 viewPos = uView * vec4(pos, 1.0);
  vPosView = viewPos.xyz;
  vNormalView = mat3(uView) * nrm;
  vColor = aColor;
  gl_Position = uProj * viewPos;
}
