#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>

#include <cstdio>
#include <iostream>
#include <ostream>
#include <string>

struct AABB
{
  glm::vec4 min;
  glm::vec4 max;
};

//Inits
bool cullingInitialization = true;
bool clusteringInitialization = true;
bool affectationInitialization = true;

//Buffers
GLuint lightBuffer;
GLuint validationBuffer;
GLuint planeBuffer;
GLuint clusterBuffer;
GLuint lightAffectionBuffer;

//Shaders
GLuint CullingShader;
GLuint ClusteringShader;
GLuint AffectationShader;

//Clustering
glm::vec3 clusterNumber;
std::vector<AABB> frustrumClusters;

//Light Affectation
GLuint maxLightPerCluster;
std::vector<GLuint> clusterLights;

GLuint DebugFunc()
{
  int r = 0;
  for (int i = 0; i < clusterLights.size(); i += 8)
  {
    if (clusterLights[i] != 0) r++;
  }
  return r;
}

void CullLights()
{
  std::vector<glm::vec4> planeNormals = GetCameraPlanes();
  uint32_t lightCount = lights().size();
  std::vector<GLuint> lightValidation;
  lightValidation.resize(lightCount + 1);
  if (cullingInitialization)
  {
    lightBuffer = makeSSBO(0, static_cast<GLsizeiptr>(lightCount * sizeof(PointLight)), lights().data());
    validationBuffer = makeSSBO(1, static_cast<GLsizeiptr>(lightValidation.size() * sizeof(GLuint)), lightValidation.data());
    planeBuffer = makeSSBO(2, static_cast<GLsizeiptr>(planeNormals.size() * sizeof(glm::vec4)), planeNormals.data());
    cullingInitialization = false;
  }
  clearSSBO(validationBuffer, 0);
  updateSSBO(lightBuffer, static_cast<GLsizeiptr>(lightCount * sizeof(PointLight)), lights().data());
  updateSSBO(planeBuffer, static_cast<GLsizeiptr>(planeNormals.size() * sizeof(glm::vec4)), planeNormals.data());
  glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
  glUseProgram(CullingShader);
  glUniform1ui(glGetUniformLocation(CullingShader, "n"), static_cast<GLuint>(lightCount));
  glDispatchCompute(ceilDiv(static_cast<GLuint>(lightCount), 256), 1, 1);
  glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
  
  readSSBO(validationBuffer, static_cast<GLsizeiptr>(lightValidation.size() * sizeof(GLuint)), lightValidation.data());
  std::cout << lightValidation[0] << std::endl;
}

void ClusterFrustrum()
{
  if (clusteringInitialization)
  {
    clusterNumber.x = 16;
    clusterNumber.y = 9;
    clusterNumber.z = 24;
    
    frustrumClusters.resize(clusterNumber.x * clusterNumber.y * clusterNumber.z);
    clusterBuffer = makeSSBO(3, static_cast<GLsizeiptr>(frustrumClusters.size() * sizeof(glm::vec3)), frustrumClusters.data());
    clusteringInitialization = false;
  }
  clearSSBO(clusterBuffer, 0);
  glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
  glUseProgram(ClusteringShader);
  glUniform1f(glGetUniformLocation(ClusteringShader, "zNear"), getNearFrustrumDistance());
  glUniform1f(glGetUniformLocation(ClusteringShader, "zFar"), getFarFrustrumDistance());
  glm::mat4 invProj = getInverseProjectionMatrix();
  glUniformMatrix4fv(glGetUniformLocation(ClusteringShader, "inverseProj"), 1, false, &invProj[0][0]);
  glUniform2i(glGetUniformLocation(ClusteringShader, "screenSize"), windowWidth(), windowHeight());
  glUniform3i(glGetUniformLocation(ClusteringShader, "gridSize"), clusterNumber.x, clusterNumber.y, clusterNumber.z);
  
  glDispatchCompute(clusterNumber.x, clusterNumber.y, clusterNumber.z);
  glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
  
  readSSBO(clusterBuffer, static_cast<GLsizeiptr>(frustrumClusters.size() * sizeof(GLuint)), frustrumClusters.data());
  //std::cout << frustrumClusters[0].max.x << std::endl;
}

void LightAffectation()
{
  if (affectationInitialization)
  {
    maxLightPerCluster = 16;
    clusterLights.resize(clusterNumber.x * clusterNumber.y * clusterNumber.z * maxLightPerCluster);
    lightAffectionBuffer = makeSSBO(4, static_cast<GLsizeiptr>(clusterLights.size() * sizeof(GLuint)), clusterLights.data());
    affectationInitialization = false;
  }
  clearSSBO(lightAffectionBuffer, 0);
  glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
  glUseProgram(AffectationShader);
  glUniform1f(glGetUniformLocation(AffectationShader, "maxPerCluster"), maxLightPerCluster);
  glUniform1ui(glGetUniformLocation(AffectationShader, "n"), lights().size() + 1);
  glUniform3i(glGetUniformLocation(AffectationShader, "gridSize"), clusterNumber.x, clusterNumber.y, clusterNumber.z);

  glDispatchCompute(clusterNumber.x, clusterNumber.y, clusterNumber.z);
  glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
  
  readSSBO(lightAffectionBuffer, static_cast<GLsizeiptr>(clusterLights.size() * sizeof(GLuint)), clusterLights.data());
  
  //std::cout << DebugFunc() << std::endl;
}

int main(int argc, char** argv) {
  const char* map = "./assets/EvilCathedral.pk3";
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--maps" && i + 1 < argc) {
      map = argv[++i];
    }
  }
  if (!map) {
    std::fprintf(stderr, "usage: %s --maps fichier.bsp\n", argv[0]);
    return 1;
  }
  if (!initWindow(1280, 720, "Compute shaders")) {
    return 1;
  }
  if (!loadMap(map)) {
    return 1;
  }
  
  CullingShader = loadComputeProgram("LightCulling.comp");
  ClusteringShader = loadComputeProgram("SpaceClustering.comp");
  AffectationShader = loadComputeProgram("LightAffectation.comp");
  
  while (!windowShouldClose()) {
    updateLights(static_cast<float>(glfwGetTime()));
    CullLights();
    ClusterFrustrum();
    LightAffectation();
    renderGBuffer();
    displayPreview();
    pollAndSwap();
  }
  shutdownWindow();
  return 0;
}
