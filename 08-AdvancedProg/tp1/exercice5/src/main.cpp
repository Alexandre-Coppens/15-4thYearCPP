#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>

static float gExposure = 1.0f;
static int gOp = 0;

void keyCallback(GLFWwindow*, int key, int, int action, int) {
  if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
  if (key == GLFW_KEY_1) gOp = 0;
  if (key == GLFW_KEY_2) gOp = 1;
  if (key == GLFW_KEY_3) gOp = 2;
  if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) gExposure *= 1.15f;
  if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT) gExposure /= 1.15f;
}

int main() {
  const int W = 1280;
  const int H = 720;
  GLFWwindow* window = initWindow(W, H, "TP1 exercice 5 - HDR");
  if (!window) return 1;
  glfwSetKeyCallback(window, keyCallback);

  Scene scene;
  scene.init(true);
  GLuint post = loadRenderProgram("fullscreen.vert", "tonemap.frag");
  GLuint emptyVao = makeEmptyVAO();
  GLuint color = createColorTexture(W, H, GL_RGBA16F);
  GLuint depth = createDepthRenderbuffer(W, H);
  GLuint fbo = createFBOColorDepth(color, depth, false);

  while (!glfwWindowShouldClose(window)) {
    float time = static_cast<float>(glfwGetTime());
    float aspect = static_cast<float>(W) / static_cast<float>(H);
    glm::mat4 view = scene.defaultView(time * 0.2f);
    glm::mat4 proj = scene.defaultProj(aspect);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.02f, 0.02f, 0.03f, 1.f);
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
    glUniform1f(glGetUniformLocation(post, "uExposure"), gExposure);
    glUniform1i(glGetUniformLocation(post, "uOperator"), gOp);
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  return 0;
}
