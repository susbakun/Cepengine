#pragma once

#include "mesh_desc.hpp"
#include <glad/gl.h>
#include <vector>

constexpr int vertexStride = 12; // floats per vertex;

class Mesh {
public:
  Mesh(const std::vector<GLfloat> &vertices, const std::vector<GLuint> &indices,
       const MeshDesc &desc);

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
  MeshDesc m_desc{};
};