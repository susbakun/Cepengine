#include "mesh.hpp"
#include "aabb.hpp"
#include "transform.hpp"

#include <cstddef>

Mesh::Mesh(const std::vector<Vertex> &vertices,
           const std::vector<GLuint> &indices, const MeshDesc &desc)
    : m_desc{desc}, m_indexCount{indices.size()} {

  for (const auto &v : vertices) {
    m_min = glm::min(m_min, v.position);
    m_max = glm::max(m_max, v.position);
  }

  // vao
  glGenVertexArrays(1, &m_vao);
  glBindVertexArray(m_vao);

  // ebo
  glGenBuffers(1, &m_ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<GLsizei>(sizeof(GLuint)) * indices.size(),
               indices.data(), GL_STATIC_DRAW);

  // vbo
  glGenBuffers(1, &m_vbo);
  glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
               vertices.data(), GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, position));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, normal));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, texCoords));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, tangent));
  glEnableVertexAttribArray(3);
  glVertexAttribIPointer(4, 4, GL_INT, sizeof(Vertex),
                         (void *)offsetof(Vertex, boneIds));
  glEnableVertexAttribArray(4);
  glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, weights));
  glEnableVertexAttribArray(5);

  glBindVertexArray(0);
}

Mesh::Mesh(Mesh &&other) noexcept
    : m_vao(std::exchange(other.m_vao, 0)),
      m_vbo(std::exchange(other.m_vbo, 0)),
      m_ebo(std::exchange(other.m_ebo, 0)),
      m_indexCount(std::exchange(other.m_indexCount, 0)),
      m_desc(std::move(other.m_desc)),
      m_instanceVbos(std::move(other.m_instanceVbos)), m_min{other.m_min},
      m_max{other.m_max} {}

void Mesh::attachInstanceBuffer(GLuint location, GLint components, GLuint vbo,
                                GLuint divisor) {
  glBindVertexArray(m_vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glVertexAttribPointer(location, components, GL_FLOAT, GL_FALSE,
                        sizeof(GLfloat) * components, nullptr);
  glEnableVertexAttribArray(location);
  glVertexAttribDivisor(location, divisor);
  glBindVertexArray(0);
}

void Mesh::addInstanceBuffer(GLuint location, GLint components,
                             const std::vector<GLfloat> &data, GLuint divisor) {
  GLuint vbo{};
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * data.size(), data.data(),
               GL_STATIC_DRAW);

  m_instanceVbos.push_back(vbo);
  attachInstanceBuffer(location, components, vbo, divisor);
}

void Mesh::renderMesh() const {
  glBindVertexArray(m_vao);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
  if (m_desc.drawMode == GL_PATCHES)
    glPatchParameteri(GL_PATCH_VERTICES, m_desc.patchVertices);
  glDrawElements(m_desc.drawMode, m_indexCount, GL_UNSIGNED_INT, nullptr);
  glBindVertexArray(0);
}

void Mesh::renderInstanced(GLsizei instances) const {
  glBindVertexArray(m_vao);
  glDrawElementsInstanced(m_desc.drawMode, m_indexCount, GL_UNSIGNED_INT,
                          nullptr, instances);
  glBindVertexArray(0);
}

void Mesh::renderInstanced(GLsizei instances, GLSLProgram &) const {
  renderInstanced(instances);
}

AABB Mesh::calculateBoundingAABB(const Transform &transform) const {
  const glm::mat4 m{transform.getMatrix()};
  glm::vec3 lo{std::numeric_limits<float>::max()};
  glm::vec3 hi{std::numeric_limits<float>::lowest()};
  for (int i{}; i < 8; i++) {
    const glm::vec3 c{i & 1 ? m_max.x : m_min.x, i & 2 ? m_max.y : m_min.y,
                      i & 4 ? m_max.z : m_min.z};
    const glm::vec3 w{m * glm::vec4{c, 1.0f}};
    lo = glm::min(lo, w);
    hi = glm::max(hi, w);
  }
  lo.y -= 1.0f; // the quad is flat: give the floor some thickness
  return AABB{lo, hi};
}

void Mesh::clearMesh() {
  if (m_ebo != 0) {
    glDeleteBuffers(1, &m_ebo);
    m_ebo = 0;
  }

  if (m_vbo != 0) {
    glDeleteBuffers(1, &m_vbo);
    m_vbo = 0;
  }

  if (m_vao != 0) {
    glDeleteVertexArrays(1, &m_vao);
    m_vao = 0;
  }

  for (GLuint vbo : m_instanceVbos)
    glDeleteBuffers(1, &vbo);

  m_instanceVbos.clear();
  m_indexCount = 0;
}

Mesh::~Mesh() { clearMesh(); }
