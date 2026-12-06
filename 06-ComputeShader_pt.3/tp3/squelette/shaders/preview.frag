#version 430 core
struct PointLight { vec4 positionRadius; vec4 colorIntensity; };
layout(std430, binding = 0) readonly buffer Lights { PointLight lights[]; };
layout(std430, binding = 1) buffer Valid { uint validList[]; };
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D posTex;
uniform sampler2D nrmTex;
uniform sampler2D albTex;
uniform vec3 viewPos;
uniform uint numberOfLights;

float Lambert(vec3 _ray, vec3 _normal)
{
  float nl = dot(_normal, _ray);
  return max(0.0, nl);
}

void main() {
  vec3 position = texture(posTex, vUv).xyz;
  vec3 normal   = texture(nrmTex, vUv).xyz;
  vec3 albedo   = texture(albTex, vUv).rgb;
  if (dot(normal, normal) < 1e-4) {
    fragColor = vec4(0.94, 0.08, 0.10, 1.0);
    return;
  }

  vec3 light = albedo * 0.2;
  vec3 viewDir = normalize(viewPos - position);
  for (int i = 0; i < numberOfLights; i++)
  {
    //if(validList[i+1] == 0) continue;
    vec3 lightPlaneDir = normalize(lights[i].positionRadius.xyz - position);
    
    float lightPlaneDist = distance(lights[i].positionRadius.xyz, position);
    float distDiff = lights[i].positionRadius.w - lightPlaneDist;
    
    float attenuation = clamp( distDiff / lights[i].positionRadius.w, 0, 1);
    light += lights[i].colorIntensity.xyz * Lambert(lightPlaneDir, normal) * attenuation;
  }

  //fragColor = vec4(normal, 1.0);
  fragColor = vec4(albedo * light, 1.0);
}