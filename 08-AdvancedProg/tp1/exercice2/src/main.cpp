#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>

static int gMode = 0;

void keyCallback(GLFWwindow*, int key, int, int action, int) {
  if (action != GLFW_PRESS) return;
  if (key == GLFW_KEY_KP_1) gMode = 0;
  if (key == GLFW_KEY_KP_2) gMode = 1;
  if (key == GLFW_KEY_KP_3) gMode = 2;
  if (key == GLFW_KEY_KP_4) gMode = 3;
}

int main() {
  const int W = 1280;
  const int H = 720;
  GLFWwindow* window = initWindow(W, H, "TP1 exercice 2 - convolutions");
  if (!window) return 1;
  glfwSetKeyCallback(window, keyCallback);

  Scene scene;
  scene.init(false);
  GLuint post = loadRenderProgram("fullscreen.vert", "post.frag");
  GLuint emptyVao = makeEmptyVAO();
  GLuint color = createColorTexture(W, H, GL_RGBA8);
  GLuint depth = createDepthRenderbuffer(W, H);
  GLuint fbo = createFBOColorDepth(color, depth, false);

  while (!glfwWindowShouldClose(window)) {
    float time = static_cast<float>(glfwGetTime());
    float aspect = static_cast<float>(W) / static_cast<float>(H);
    glm::mat4 view = scene.defaultView(time * 0.15f);
    glm::mat4 proj = scene.defaultProj(aspect);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.08f, 0.09f, 0.12f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    scene.draw(view, proj, time);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, W, H);
    glDisable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(post);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, color);
    glUniform1i(glGetUniformLocation(post, "uColor"), 0);
    glUniform1i(glGetUniformLocation(post, "uMode"), gMode);
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  return 0;
}
