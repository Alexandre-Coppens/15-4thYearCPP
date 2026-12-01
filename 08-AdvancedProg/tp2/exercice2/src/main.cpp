#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>
#include <glm/vec3.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <string>

int main() {
  const int W = 1280;
  const int H = 720;
  GLFWwindow* window = initWindow(W, H, "TP2 exercice 2 - deferred");
  if (!window) return 1;

  Scene scene;
  scene.init(false);
  GLuint gbufferProg = loadRenderProgram("gbuffer.vert", "gbuffer.frag");
  GLuint lighting = loadRenderProgram("fullscreen.vert", "lighting.frag");
  GLuint emptyVao = makeEmptyVAO();

  GLuint albedo = createColorTexture(W, H, GL_RGBA8);
  GLuint normal = createColorTexture(W, H, GL_RGBA16F);
  GLuint depth = createDepthTexture(W, H);
  GLuint colors[2] = {albedo, normal};
  GLuint fbo = createFBOMRT(colors, 2, depth);

  const int N = 8;

  while (!glfwWindowShouldClose(window)) {
    float time = static_cast<float>(glfwGetTime());
    float aspect = static_cast<float>(W) / static_cast<float>(H);
    glm::mat4 view = scene.defaultView(time * 0.15f);
    glm::mat4 proj = scene.defaultProj(aspect);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(gbufferProg);
    glUniformMatrix4fv(glGetUniformLocation(gbufferProg, "uView"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(gbufferProg, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform1f(glGetUniformLocation(gbufferProg, "uTime"), time);
    glBindVertexArray(scene.vao);
    glDrawElements(GL_TRIANGLES, scene.indexCount, GL_UNSIGNED_INT, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, W, H);
    glDisable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(lighting);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, albedo);
    glUniform1i(glGetUniformLocation(lighting, "uAlbedo"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, normal);
    glUniform1i(glGetUniformLocation(lighting, "uNormal"), 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, depth);
    glUniform1i(glGetUniformLocation(lighting, "uDepth"), 2);
    glm::mat4 invProj = glm::inverse(proj);
    glUniformMatrix4fv(glGetUniformLocation(lighting, "uInvProj"), 1, GL_FALSE, glm::value_ptr(invProj));
    glUniform1i(glGetUniformLocation(lighting, "uNumLights"), N);
    for (int i = 0; i < N; ++i) {
      float a = time * 0.7f + i * 0.785f;
      glm::vec3 worldPos(std::cos(a) * 3.f, 1.2f + 0.3f * std::sin(a * 1.7f), std::sin(a) * 3.f);
      glm::vec3 viewPos = glm::vec3(view * glm::vec4(worldPos, 1.f));
      glm::vec3 col(0.4f + 0.6f * ((i * 37) % 3 == 0),
                    0.4f + 0.6f * ((i * 37) % 3 == 1),
                    0.4f + 0.6f * ((i * 37) % 3 == 2));
      glUniform3fv(glGetUniformLocation(lighting, ("uLightPos[" + std::to_string(i) + "]").c_str()), 1,
                   glm::value_ptr(viewPos));
      glUniform3fv(glGetUniformLocation(lighting, ("uLightColor[" + std::to_string(i) + "]").c_str()), 1,
                   glm::value_ptr(col));
      glUniform1f(glGetUniformLocation(lighting, ("uLightRadius[" + std::to_string(i) + "]").c_str()), 5.f);
    }
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  return 0;
}
