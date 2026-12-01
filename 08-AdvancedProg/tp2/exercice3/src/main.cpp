#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>
#include <glm/vec3.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

static float frand() { return static_cast<float>(rand()) / static_cast<float>(RAND_MAX); }

int main() {
  const int W = 1280;
  const int H = 720;
  GLFWwindow* window = initWindow(W, H, "TP2 exercice 3 - SSAO");
  if (!window) return 1;

  Scene scene;
  scene.init(false);
  GLuint gbufferProg = loadRenderProgram("gbuffer.vert", "gbuffer.frag");
  GLuint lighting = loadRenderProgram("fullscreen.vert", "lighting.frag");
  GLuint ssaoProg = loadRenderProgram("fullscreen.vert", "ssao.frag");
  GLuint blurProg = loadRenderProgram("fullscreen.vert", "ssao_blur.frag");
  GLuint composite = loadRenderProgram("fullscreen.vert", "composite.frag");
  GLuint emptyVao = makeEmptyVAO();

  GLuint albedo = createColorTexture(W, H, GL_RGBA8);
  GLuint normal = createColorTexture(W, H, GL_RGBA16F);
  GLuint depth = createDepthTexture(W, H);
  GLuint colors[2] = {albedo, normal};
  GLuint gbo = createFBOMRT(colors, 2, depth);

  GLuint litColor = createColorTexture(W, H, GL_RGBA8);
  GLuint litDepth = createDepthRenderbuffer(W, H);
  GLuint litFbo = createFBOColorDepth(litColor, litDepth, false);

  GLuint ssaoTex = createColorTexture(W, H, GL_R8);
  GLuint ssaoDepth = createDepthRenderbuffer(W, H);
  GLuint ssaoFbo = createFBOColorDepth(ssaoTex, ssaoDepth, false);

  GLuint ssaoBlurTex = createColorTexture(W, H, GL_R8);
  GLuint ssaoBlurDepth = createDepthRenderbuffer(W, H);
  GLuint ssaoBlurFbo = createFBOColorDepth(ssaoBlurTex, ssaoBlurDepth, false);

  // noise 4x4
  std::vector<float> noise(16 * 3);
  for (int i = 0; i < 16; ++i) {
    noise[i * 3 + 0] = frand() * 2.f - 1.f;
    noise[i * 3 + 1] = frand() * 2.f - 1.f;
    noise[i * 3 + 2] = 0.f;
  }
  GLuint noiseTex = 0;
  glGenTextures(1, &noiseTex);
  glBindTexture(GL_TEXTURE_2D, noiseTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, 4, 4, 0, GL_RGB, GL_FLOAT, noise.data());
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

  const int K = 32;
  std::vector<glm::vec3> samples(K);
  for (int i = 0; i < K; ++i) {
    glm::vec3 s(frand() * 2.f - 1.f, frand() * 2.f - 1.f, frand());
    s = glm::normalize(s) * frand();
    float scale = static_cast<float>(i) / static_cast<float>(K);
    scale = 0.1f + scale * scale * 0.9f;
    samples[i] = s * scale;
  }

  const int N = 6;

  while (!glfwWindowShouldClose(window)) {
    float time = static_cast<float>(glfwGetTime());
    float aspect = static_cast<float>(W) / static_cast<float>(H);
    glm::mat4 view = scene.defaultView(time * 0.1f);
    glm::mat4 proj = scene.defaultProj(aspect);
    glm::mat4 invProj = glm::inverse(proj);

    // G-buffer
    glBindFramebuffer(GL_FRAMEBUFFER, gbo);
    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(gbufferProg);
    glUniformMatrix4fv(glGetUniformLocation(gbufferProg, "uView"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(gbufferProg, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform1f(glGetUniformLocation(gbufferProg, "uTime"), time);
    glBindVertexArray(scene.vao);
    glDrawElements(GL_TRIANGLES, scene.indexCount, GL_UNSIGNED_INT, 0);

    // lighting into litFbo
    glBindFramebuffer(GL_FRAMEBUFFER, litFbo);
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
    glUniformMatrix4fv(glGetUniformLocation(lighting, "uInvProj"), 1, GL_FALSE, glm::value_ptr(invProj));
    glUniform1i(glGetUniformLocation(lighting, "uNumLights"), N);
    for (int i = 0; i < N; ++i) {
      float a = i * 1.047f;
      glm::vec3 worldPos(std::cos(a) * 2.5f, 1.5f, std::sin(a) * 2.5f);
      glm::vec3 viewPos = glm::vec3(view * glm::vec4(worldPos, 1.f));
      glm::vec3 col(1.f, 0.9f, 0.8f);
      glUniform3fv(glGetUniformLocation(lighting, ("uLightPos[" + std::to_string(i) + "]").c_str()), 1,
                   glm::value_ptr(viewPos));
      glUniform3fv(glGetUniformLocation(lighting, ("uLightColor[" + std::to_string(i) + "]").c_str()), 1,
                   glm::value_ptr(col));
      glUniform1f(glGetUniformLocation(lighting, ("uLightRadius[" + std::to_string(i) + "]").c_str()), 6.f);
    }
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // SSAO
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoFbo);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(ssaoProg);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depth);
    glUniform1i(glGetUniformLocation(ssaoProg, "uDepth"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, normal);
    glUniform1i(glGetUniformLocation(ssaoProg, "uNormal"), 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, noiseTex);
    glUniform1i(glGetUniformLocation(ssaoProg, "uNoise"), 2);
    glUniformMatrix4fv(glGetUniformLocation(ssaoProg, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniformMatrix4fv(glGetUniformLocation(ssaoProg, "uInvProj"), 1, GL_FALSE, glm::value_ptr(invProj));
    glUniform1i(glGetUniformLocation(ssaoProg, "uKernelSize"), K);
    glUniform1f(glGetUniformLocation(ssaoProg, "uRadius"), 0.6f);
    glUniform1f(glGetUniformLocation(ssaoProg, "uBias"), 0.025f);
    glUniform2f(glGetUniformLocation(ssaoProg, "uNoiseScale"), W / 4.f, H / 4.f);
    for (int i = 0; i < K; ++i) {
      glUniform3fv(glGetUniformLocation(ssaoProg, ("uSamples[" + std::to_string(i) + "]").c_str()), 1,
                   glm::value_ptr(samples[i]));
    }
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // blur
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFbo);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(blurProg);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ssaoTex);
    glUniform1i(glGetUniformLocation(blurProg, "uSSAO"), 0);
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // composite to screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(composite);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, litColor);
    glUniform1i(glGetUniformLocation(composite, "uColor"), 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, ssaoBlurTex);
    glUniform1i(glGetUniformLocation(composite, "uSSAO"), 1);
    glUniform1f(glGetUniformLocation(composite, "uStrength"), 1.0f);
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  return 0;
}
