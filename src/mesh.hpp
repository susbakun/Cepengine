#pragma once

#include <glad/gl.h>
#include <vector>

enum class MeshLayout {
  Triangles,          // normal rendering
  TrianglesAdjacency, // geometry shaders that need neighbor info
};

constexpr int vertexStride = 12; // floats per vertex;

class Mesh {
public:
  Mesh(const std::vector<GLfloat> &vertices, const std::vector<GLuint> &indices,
       GLenum drawMode = GL_TRIANGLES, GLint patchVertices = 0);

  Mesh(const Mesh &) = delete;
  Mesh &operator=(const Mesh &) = delete;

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
  GLenum m_drawMode{};
  GLint m_patchVertices{0};
};