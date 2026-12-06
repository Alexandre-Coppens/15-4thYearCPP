#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

static int gMode = 0;
void keyCallback(GLFWwindow*, int key, int, int action, int) {
  if (action != GLFW_PRESS) return;
  if (key == GLFW_KEY_1) gMode = 0;
  if (key == GLFW_KEY_2) gMode = 1;
  if (key == GLFW_KEY_3) gMode = 2;
}

int main() {
  const int W = 1280;
  const int H = 720;
  GLFWwindow* window = initWindow(W, H, "TP2 exercice 1 - MRT");
  if (!window) return 1;
  glfwSetKeyCallback(window, keyCallback);

  Scene scene;
  scene.init(false);
  GLuint gbufferProg = loadRenderProgram("gbuffer.vert", "gbuffer.frag");
  GLuint preview = loadRenderProgram("fullscreen.vert", "preview.frag");
  GLuint emptyVao = makeEmptyVAO();

  GLuint albedo = 0, normal = 0, depth = 0, fbo = 0;
  // DONE : createColorTexture albedo RGBA8, normal RGBA16F, depth texture
  // DONE : createFBOMRT (glDrawBuffers deja appele dans le helper)
  
  albedo = createColorTexture(W, H, GL_RGBA8);
  normal = createColorTexture(W, H, GL_RGBA16F);
  depth = createDepthTexture(W, H);
  GLuint colorArr[3] = {albedo, normal};
  fbo = createFBOMRT(&colorArr[0], 2, depth);

  while (!glfwWindowShouldClose(window)) {
    float time = static_cast<float>(glfwGetTime());
    float aspect = static_cast<float>(W) / static_cast<float>(H);
    glm::mat4 view = scene.defaultView(time * 0.2f);
    glm::mat4 proj = scene.defaultProj(aspect);

    // TODO : binder fbo, clear, utiliser gbufferProg + scene mesh (ou scene.draw adapte)
    // Pour simplifier le squelette : reutiliser scene.vao via un draw manuel.
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.f, 0.f, 0.f, 1.f);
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
    glUseProgram(preview);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, albedo);
    glUniform1i(glGetUniformLocation(preview, "uAlbedo"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, normal);
    glUniform1i(glGetUniformLocation(preview, "uNormal"), 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, depth);
    glUniform1i(glGetUniformLocation(preview, "uDepth"), 2);
    glUniform1i(glGetUniformLocation(preview, "uMode"), gMode);
    glUniform1f(glGetUniformLocation(preview, "uNear"), 0.1f);
    glUniform1f(glGetUniformLocation(preview, "uFar"), 80.f);
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  return 0;
}
