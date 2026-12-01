#pragma once
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <GL/glew.h>
#define GLFW_INCLUDE_NONE
inline void initGLLoader() {
  glewExperimental = GL_TRUE;
  (void)glewInit();
}
#else
#include <epoxy/gl.h>
inline void initGLLoader() {}
#endif

struct GLFWwindow;

GLuint loadRenderProgram(const char* vert, const char* frag);
GLFWwindow* initWindow(int width, int height, const char* title);
GLuint makeEmptyVAO();

GLuint createColorTexture(int w, int h, GLenum internalFormat);
GLuint createDepthRenderbuffer(int w, int h);
GLuint createDepthTexture(int w, int h);
GLuint createFBOColorDepth(GLuint colorTex, GLuint depthAttachment, bool depthIsTexture);
GLuint createFBOMRT(GLuint* colors, int nColors, GLuint depthTex);
void checkFramebuffer();
