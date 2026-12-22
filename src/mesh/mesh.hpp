#pragma once

#include "mesh_desc.hpp"

#include <cstddef>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

class Material;
class GLSLProgram;

struct Vertex {
  glm::vec3 Position;
  glm::vec3 Normal;
  glm::vec2 TexCoords;
  glm::vec4 Tangent;

  glm::ivec4 BoneIDs{-1};
  glm::vec4 Weights{0.0f};
};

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
  void renderInstanced(GLsizei instances) const;
  void renderInstanced(GLsizei instances, GLSLProgram &) const;

  void clearMesh();

  ~Mesh();

private:
  GLuint m_vao{};
  GLuint m_vbo{};
  GLuint m_ebo{};

  std::size_t m_indexCount{};
  MeshDesc m_desc{};
  std::vector<GLuint> m_instanceVbos{};
};