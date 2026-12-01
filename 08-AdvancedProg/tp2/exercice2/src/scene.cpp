#include "scene.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <vector>

namespace {
struct Vertex {
  float px, py, pz;
  float nx, ny, nz;
  float r, g, b;
};

void pushBox(std::vector<Vertex>& out, std::vector<unsigned>& idx, float cx, float cy, float cz,
             float sx, float sy, float sz, float r, float g, float b) {
  const float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
  const float v[8][3] = {
      {cx - hx, cy - hy, cz - hz}, {cx + hx, cy - hy, cz - hz}, {cx + hx, cy + hy, cz - hz},
      {cx - hx, cy + hy, cz - hz}, {cx - hx, cy - hy, cz + hz}, {cx + hx, cy - hy, cz + hz},
      {cx + hx, cy + hy, cz + hz}, {cx - hx, cy + hy, cz + hz}};
  const int faces[6][4] = {{0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 3, 7},
                           {1, 5, 6, 2}, {3, 2, 6, 7}, {4, 5, 1, 0}};
  const float nrm[6][3] = {{0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
  for (int f = 0; f < 6; ++f) {
    unsigned base = static_cast<unsigned>(out.size());
    for (int k = 0; k < 4; ++k) {
      Vertex vert;
      vert.px = v[faces[f][k]][0];
      vert.py = v[faces[f][k]][1];
      vert.pz = v[faces[f][k]][2];
      vert.nx = nrm[f][0];
      vert.ny = nrm[f][1];
      vert.nz = nrm[f][2];
      vert.r = r;
      vert.g = g;
      vert.b = b;
      out.push_back(vert);
    }
    idx.push_back(base + 0);
    idx.push_back(base + 1);
    idx.push_back(base + 2);
    idx.push_back(base + 0);
    idx.push_back(base + 2);
    idx.push_back(base + 3);
  }
}
}

void Scene::init(bool useHdrLights) {
  hdrLights = useHdrLights;
  program = loadRenderProgram("scene.vert", "scene.frag");

  std::vector<Vertex> verts;
  std::vector<unsigned> inds;
  pushBox(verts, inds, 0.f, -0.05f, 0.f, 12.f, 0.1f, 12.f, 0.45f, 0.45f, 0.48f);
  pushBox(verts, inds, -2.f, 0.6f, -1.f, 1.2f, 1.2f, 1.2f, 0.85f, 0.25f, 0.2f);
  pushBox(verts, inds, 1.5f, 0.5f, 1.2f, 1.f, 1.f, 1.f, 0.2f, 0.55f, 0.9f);
  pushBox(verts, inds, 0.2f, 0.9f, -2.2f, 0.8f, 1.8f, 0.8f, 0.2f, 0.8f, 0.35f);
  pushBox(verts, inds, 2.5f, 0.35f, -0.5f, 1.4f, 0.7f, 0.7f, 0.95f, 0.85f, 0.2f);

  indexCount = static_cast<int>(inds.size());
  glGenVertexArrays(1, &vao);
  glGenBuffers(1, &vbo);
  glGenBuffers(1, &ebo);
  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size() * sizeof(Vertex)), verts.data(),
               GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(inds.size() * sizeof(unsigned)),
               inds.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        reinterpret_cast<void*>(3 * sizeof(float)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        reinterpret_cast<void*>(6 * sizeof(float)));
  glBindVertexArray(0);
}

glm::mat4 Scene::defaultView(float time) const {
  float ang = time * 0.35f;
  glm::vec3 eye(std::cos(ang) * 7.f, 3.5f, std::sin(ang) * 7.f);
  return glm::lookAt(eye, glm::vec3(0.f, 0.5f, 0.f), glm::vec3(0.f, 1.f, 0.f));
}

glm::mat4 Scene::defaultProj(float aspect) const {
  return glm::perspective(glm::radians(50.f), aspect, 0.1f, 80.f);
}

void Scene::draw(const glm::mat4& view, const glm::mat4& proj, float time) const {
  glUseProgram(program);
  glUniformMatrix4fv(glGetUniformLocation(program, "uView"), 1, GL_FALSE, glm::value_ptr(view));
  glUniformMatrix4fv(glGetUniformLocation(program, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
  glUniform1f(glGetUniformLocation(program, "uTime"), time);
  glUniform1i(glGetUniformLocation(program, "uHdr"), hdrLights ? 1 : 0);
  glBindVertexArray(vao);
  glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}
