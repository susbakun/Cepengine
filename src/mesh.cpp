#include "mesh.hpp"

Mesh::Mesh(const std::vector<GLfloat> &vertices,
           const std::vector<GLuint> &indices, GLenum drawMode,
           GLint patchVertices)
    : m_drawMode{drawMode}, m_patchVertices{patchVertices} {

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

void Mesh::renderMesh() const {
  glBindVertexArray(m_vao);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
  if (m_drawMode == GL_PATCHES)
    glPatchParameteri(GL_PATCH_VERTICES, m_patchVertices);
  glDrawElements(m_drawMode, m_indexCount, GL_UNSIGNED_INT, nullptr);
  glBindVertexArray(0);
}

void Mesh::renderMeshViaArrayBuffer() const {
  glBindVertexArray(m_vao);
  glDrawArrays(m_drawMode, 0, m_verticesCount);
  glBindVertexArray(0);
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

  m_indexCount = 0;
}

Mesh::~Mesh() { clearMesh(); }