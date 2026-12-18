#include "mesh.hpp"

Mesh::Mesh(const std::vector<GLfloat> &vertices,
           const std::vector<GLuint> &indices, const MeshDesc &desc)
    : m_desc{desc} {

  m_indexCount = indices.size();
  m_verticesCount = vertices.size() / vertexStride;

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
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizei>(sizeof(GLfloat)) * vertices.size(),
               vertices.data(), GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                        sizeof(GLfloat) * vertexStride, nullptr);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                        sizeof(GLfloat) * vertexStride,
                        (void *)(sizeof(GLfloat) * 3));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                        sizeof(GLfloat) * vertexStride,
                        (void *)(sizeof(GLfloat) * 6));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE,
                        sizeof(GLfloat) * vertexStride,
                        (void *)(sizeof(GLfloat) * 8));
  glEnableVertexAttribArray(3);

  glBindVertexArray(0);
}

Mesh::Mesh(Mesh &&other) noexcept
    : m_vao(std::exchange(other.m_vao, 0)),
      m_vbo(std::exchange(other.m_vbo, 0)),
      m_ebo(std::exchange(other.m_ebo, 0)),
      m_indexCount(std::exchange(other.m_indexCount, 0)),
      m_verticesCount(std::exchange(other.m_verticesCount, 0)),
      m_desc(std::move(other.m_desc)),
      m_instanceVbos(std::move(other.m_instanceVbos)) {}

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

void Mesh::renderMeshViaArrayBuffer() const {
  glBindVertexArray(m_vao);
  glDrawArrays(m_desc.drawMode, 0, m_verticesCount);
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