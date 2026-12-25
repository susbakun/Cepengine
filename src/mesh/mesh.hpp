#pragma once

#include "mesh_desc.hpp"

#include <cstddef>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

class Material;
class GLSLProgram;
class AABB;
class Transform;

struct Vertex {
  glm::vec3 position;
  glm::vec3 normal{0.0f, 1.0f, 0.0f};
  glm::vec2 texCoords{0.0f};
  glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};

  glm::ivec4 boneIds{-1};
  glm::vec4 weights{0.0f};
};

class Mesh {
public:
  Mesh(const std::vector<Vertex> &vertices, const std::vector<GLuint> &indices,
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

  AABB calculateBoundingAABB(const Transform &transform) const;

  void clearMesh();

  ~Mesh();

private:
  GLuint m_vao{};
  GLuint m_vbo{};
  GLuint m_ebo{};

  std::size_t m_indexCount{};
  MeshDesc m_desc{};
  std::vector<GLuint> m_instanceVbos{};

  // Bounding Collider
  glm::vec3 m_min{std::numeric_limits<float>::max()};
  glm::vec3 m_max{std::numeric_limits<float>::lowest()};
};
