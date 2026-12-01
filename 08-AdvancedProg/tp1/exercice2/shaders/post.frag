#version 430 core
in vec2 vUv;
uniform sampler2D uColor;
uniform int uMode; // 0 identity, 1 blur, 2 sobel, 3 laplace
out vec4 fragColor;

float luma(vec3 c) {
  return dot(c, vec3(0.299, 0.587, 0.114));
}

vec4[9] getNeighbours(ivec2 p, ivec2 size){
  vec4 array[9];
  array[0] = texelFetch(uColor, clamp(p + ivec2(-1, -1), ivec2(0), size - 1), 0);
  array[1] = texelFetch(uColor, clamp(p + ivec2( 0, -1), ivec2(0), size - 1), 0);
  array[2] = texelFetch(uColor, clamp(p + ivec2( 1, -1), ivec2(0), size - 1), 0);
  array[3] = texelFetch(uColor, clamp(p + ivec2(-1,  0), ivec2(0), size - 1), 0);
  array[4] = texelFetch(uColor, clamp(p + ivec2( 0,  0), ivec2(0), size - 1), 0);
  array[5] = texelFetch(uColor, clamp(p + ivec2( 1,  0), ivec2(0), size - 1), 0);
  array[6] = texelFetch(uColor, clamp(p + ivec2(-1,  1), ivec2(0), size - 1), 0);
  array[7] = texelFetch(uColor, clamp(p + ivec2( 0,  1), ivec2(0), size - 1), 0);
  array[8] = texelFetch(uColor, clamp(p + ivec2( 1,  1), ivec2(0), size - 1), 0);
  return array;
}

vec4 getBluredColor(vec4 neighbours[9])
{
  vec4 blurColor;
  blurColor += neighbours[0];
  blurColor += neighbours[1];
  blurColor += neighbours[2];
  blurColor += neighbours[3];
  blurColor += neighbours[4];
  blurColor += neighbours[5];
  blurColor += neighbours[6];
  blurColor += neighbours[7];
  blurColor += neighbours[8];
  return blurColor /= 9;
}

vec4 matriceReduction(vec4 neighbours[9], mat3 matrice)
{
  neighbours[0] *= matrice[0].x;
  neighbours[1] *= matrice[0].y;
  neighbours[2] *= matrice[0].z;
  neighbours[3] *= matrice[1].x;
  neighbours[4] *= matrice[1].y;
  neighbours[5] *= matrice[1].z;
  neighbours[6] *= matrice[2].x;
  neighbours[7] *= matrice[2].y;
  neighbours[8] *= matrice[2].z;
  
  neighbours[0] += neighbours[1];
  neighbours[0] += neighbours[2];
  neighbours[0] += neighbours[3];
  neighbours[0] += neighbours[4];
  neighbours[0] += neighbours[5];
  neighbours[0] += neighbours[6];
  neighbours[0] += neighbours[7];
  neighbours[0] += neighbours[8];
  return neighbours[0];
}

vec4 getSobel(vec4 neighbours[9])
{
  mat3 sobelA = mat3( vec3(-1,0,1), 
                      vec3(-2,0,2), 
                      vec3(-1,0,1));
  
  mat3 sobelB = mat3( vec3(-1,-2,-1), 
                      vec3( 0, 0, 0), 
                      vec3( 1, 2, 1));

  vec4 Gx = matriceReduction(neighbours, sobelA);
  vec4 Gy = matriceReduction(neighbours, sobelB);
  
  Gx *= Gx;
  Gy *= Gy;
  
  Gx += Gy;
  Gx = sqrt(Gx);
  
  return Gx;
}

vec4 getLaplacien(vec4 neighbours[9])
{
  mat3 laplacien = mat3(  vec3(0, 1,0), 
                          vec3(1,-4,1), 
                          vec3(0, 1,0));
  
  vec4 L = matriceReduction(neighbours, laplacien);

  return L;
}

void main() {
  ivec2 size = textureSize(uColor, 0);
  ivec2 p = ivec2(vUv * vec2(size));
  if (uMode == 0) {
    fragColor = texelFetch(uColor, clamp(p, ivec2(0), size - 1), 0);
    return;
  }
  // TODO : convolution 3x3 selon uMode (blur / sobel / laplace)
  vec4 neighbours[9] = getNeighbours(p, size);
  if (uMode == 1) {
    fragColor = getBluredColor(neighbours);
    return;
  }
  if (uMode == 2) {
    fragColor = neighbours[4] + getSobel(neighbours);
    return;
  }
  if (uMode == 3) {
    fragColor = getLaplacien(neighbours);
    return;
  }
}
