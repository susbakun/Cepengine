#pragma once

#include <glad/gl.h>
#include <vector>

class Mesh {
public:
  Mesh() = default;

  void createMesh(const std::vector<GLfloat> &vertices,
                  const std::vector<GLuint> &indices);

  void renderMesh() const;
  void renderMeshViaArrayBuffer() const;

  void clearMesh();

  ~Mesh();

private:
  GLuint m_vao{};
  GLuint m_vbo{};
  GLuint m_ebo{};

  GLsizei m_indexCount{};
  GLsizei m_verticesCount{};
};