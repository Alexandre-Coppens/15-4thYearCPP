#pragma once
#include "gl_utils.hpp"
#include <glm/mat4x4.hpp>

struct Scene {
  GLuint vao = 0;
  GLuint vbo = 0;
  GLuint ebo = 0;
  GLuint program = 0;
  int indexCount = 0;
  bool hdrLights = false;

  void init(bool useHdrLights = false);
  void draw(const glm::mat4& view, const glm::mat4& proj, float time) const;
  glm::mat4 defaultView(float time) const;
  glm::mat4 defaultProj(float aspect) const;
};
