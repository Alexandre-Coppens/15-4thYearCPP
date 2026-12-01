#include "gl_utils.hpp"

#include <GLFW/glfw3.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
GLFWwindow* gWindow = 0;

std::string readFile(const std::string& path) {
  std::ifstream in(path.c_str());
  if (!in) throw std::runtime_error("lecture impossible : " + path);
  std::stringstream ss;
  ss << in.rdbuf();
  return ss.str();
}
GLuint compile(GLenum type, const std::string& src, const std::string& name) {
  GLuint shader = glCreateShader(type);
  const char* c = src.c_str();
  glShaderSource(shader, 1, &c, 0);
  glCompileShader(shader);
  GLint ok = 0;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[2048];
    glGetShaderInfoLog(shader, sizeof(log), 0, log);
    throw std::runtime_error(name + " : " + log);
  }
  return shader;
}
GLuint link(GLuint a, GLuint b) {
  GLuint program = glCreateProgram();
  glAttachShader(program, a);
  if (b) glAttachShader(program, b);
  glLinkProgram(program);
  GLint ok = 0;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[2048];
    glGetProgramInfoLog(program, sizeof(log), 0, log);
    throw std::runtime_error(std::string("link : ") + log);
  }
  glDeleteShader(a);
  if (b) glDeleteShader(b);
  return program;
}
std::string shaderPath(const char* path) {
  std::ifstream direct(path);
  if (direct) return path;
  return std::string(SHADER_DIR) + "/" + path;
}
}

GLuint loadRenderProgram(const char* vert, const char* frag) {
  return link(compile(GL_VERTEX_SHADER, readFile(shaderPath(vert)), vert),
              compile(GL_FRAGMENT_SHADER, readFile(shaderPath(frag)), frag));
}

GLFWwindow* initWindow(int width, int height, const char* title) {
  if (!glfwInit()) return 0;
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  gWindow = glfwCreateWindow(width, height, title, 0, 0);
  if (!gWindow) {
    glfwTerminate();
    return 0;
  }
  glfwMakeContextCurrent(gWindow);
  initGLLoader();
  glfwSwapInterval(1);
  return gWindow;
}

GLuint makeEmptyVAO() {
  GLuint vao = 0;
  glGenVertexArrays(1, &vao);
  return vao;
}

GLuint createColorTexture(int w, int h, GLenum internalFormat) {
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  GLenum format = GL_RGBA;
  GLenum type = GL_UNSIGNED_BYTE;
  if (internalFormat == GL_RGBA16F || internalFormat == GL_RGB16F ||
      internalFormat == GL_R16F) {
    type = GL_FLOAT;
  }
  if (internalFormat == GL_RGB16F) format = GL_RGB;
  if (internalFormat == GL_R16F || internalFormat == GL_R8) format = GL_RED;
  glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, type, 0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_2D, 0);
  return tex;
}

GLuint createDepthRenderbuffer(int w, int h) {
  GLuint rbo = 0;
  glGenRenderbuffers(1, &rbo);
  glBindRenderbuffer(GL_RENDERBUFFER, rbo);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
  glBindRenderbuffer(GL_RENDERBUFFER, 0);
  return rbo;
}

GLuint createDepthTexture(int w, int h) {
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT,
               GL_UNSIGNED_INT, 0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_2D, 0);
  return tex;
}

void checkFramebuffer() {
  GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  if (status != GL_FRAMEBUFFER_COMPLETE) {
    throw std::runtime_error("FBO incomplet");
  }
}

GLuint createFBOColorDepth(GLuint colorTex, GLuint depthAttachment, bool depthIsTexture) {
  GLuint fbo = 0;
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTex, 0);
  if (depthIsTexture) {
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthAttachment, 0);
  } else {
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                              depthAttachment);
  }
  GLenum bufs[] = {GL_COLOR_ATTACHMENT0};
  glDrawBuffers(1, bufs);
  checkFramebuffer();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  return fbo;
}

GLuint createFBOMRT(GLuint* colors, int nColors, GLuint depthTex) {
  GLuint fbo = 0;
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  std::vector<GLenum> bufs(static_cast<size_t>(nColors));
  for (int i = 0; i < nColors; ++i) {
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, colors[i], 0);
    bufs[static_cast<size_t>(i)] = GL_COLOR_ATTACHMENT0 + i;
  }
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex, 0);
  glDrawBuffers(nColors, bufs.data());
  checkFramebuffer();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  return fbo;
}
