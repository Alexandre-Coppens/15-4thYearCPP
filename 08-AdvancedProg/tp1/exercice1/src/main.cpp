#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

int main() {
  const int W = 1280;
  const int H = 720;
  GLFWwindow* window = initWindow(W, H, "TP1 exercice 1 - FBO");
  if (!window) return 1;

  Scene scene;
  scene.init(false);
  GLuint post = loadRenderProgram("fullscreen.vert", "post.frag");
  GLuint emptyVao = makeEmptyVAO();

  GLuint color = 0;
  GLuint depth = 0;
  GLuint fbo = 0;
  
  // DONE : createColorTexture(W, H, GL_RGBA8)
  // DONE : createDepthRenderbuffer(W, H)
  // DONE : createFBOColorDepth(color, depth, false)
  color = createColorTexture(W, H, GL_RGBA8);
  depth = createDepthTexture(W, H);
  fbo = createFBOColorDepth(color, depth, false);

  while (!glfwWindowShouldClose(window)) {
    float time = static_cast<float>(glfwGetTime());
    float aspect = static_cast<float>(W) / static_cast<float>(H);
    glm::mat4 view = scene.defaultView(time);
    glm::mat4 proj = scene.defaultProj(aspect);
    (void)view;
    (void)proj;

    // DONE : binder fbo, viewport W H, clear, scene.draw, unbind
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, W, H);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    scene.draw(view, proj, time);
    glDisable(GL_DEPTH_TEST);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // DONE : binder color, uniform uColor = 0
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, color);
    glUseProgram(post);
    glUniform1i(glGetUniformLocation(post, "uColor"), 0);
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  return 0;
}
