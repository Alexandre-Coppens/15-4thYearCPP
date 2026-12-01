#version 430 core
in vec2 vUv;
uniform sampler2D uColor;
out vec4 fragColor;
void main() {
  // DONE : echantillonner uColor et ecrire fragColor
  fragColor = vec4(texture(uColor, vUv));
  fragColor = vec4((fragColor.x * vec3(0.393, 0.349, 0.272)) +
              (fragColor.y * vec3(0.769, 0.686, 0.534)) +
              (fragColor.z * vec3(0.189, 0.168, 0.131)), fragColor.w);
}