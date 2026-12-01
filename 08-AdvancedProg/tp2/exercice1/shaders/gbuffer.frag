#version 430 core
in vec3 vNormalView;
in vec3 vColor;
layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec4 outNormal;
void main() {
  // TODO : ecrire albedo et normale normalisee (espace vue)
  outAlbedo = vec4(vColor, 1.0);
  outNormal = vec4(0.0, 0.0, 1.0, 1.0);
}
