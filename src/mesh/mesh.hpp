#pragma once

#include "mesh_desc.hpp"
#include <glad/gl.h>
#include <vector>

class Material;
class GLSLProgram;

constexpr int vertexStride = 12; // floats per vertex;

class Mesh {
public:
  Mesh(const std::vector<GLfloat> &vertices, const std::vector<GLuint> &indices,
       const MeshDesc &desc);

  Mesh(const Mesh &) = delete;
  Mesh &operator=(const Mesh &) = delete;
  Mesh(Mesh &&other) noexcept;

  void attachInstanceBuffer(GLuint location, GLint components, GLuint vbo,
                            GLuint divisor);
  void addInstanceBuffer(GLuint location, GLint components,
                         const std::vector<GLfloat> &data, GLuint divisor = 1);

  void renderMesh() const;
  void renderMeshViaArrayBuffer() const;
  void renderInstanced(GLsizei instances) const;
  void renderInstanced(GLsizei instances, GLSLProgram &) const;

  void clearMesh();

  ~Mesh();

private:
  GLuint m_vao{};
  GLuint m_vbo{};
  GLuint m_ebo{};

  GLsizei m_indexCount{};
  GLsizei m_verticesCount{};
  MeshDesc m_desc{};
  std::vector<GLuint> m_instanceVbos{};
};