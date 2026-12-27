#pragma once

#include "bone_info.hpp"
#include "material.hpp"
#include "mesh.hpp"
#include "mesh_desc.hpp"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <filesystem>
#include <limits>
#include <memory>
#include <string>
#include <vector>

struct Assets;
class GLSLProgram;
class Transform;
class BoundingSphere;
class AABB;

class Model {
public:
  Model(const std::string &fileName, Assets &assets,
        const MeshDesc &desc = MeshPresets::Surface);
  void renderModel(GLSLProgram &shader) const;

  void attachInstanceBuffer(GLuint location, GLint components, GLuint vbo,
                            GLuint divisor);
  void renderInstanced(GLsizei instances, GLSLProgram &shader) const;

  std::map<std::string, BoneInfo> &getBoneInfoMap();
  int &getBoneCount();

  BoundingSphere calculateBoundingSphere(const Transform &transform);
  AABB calculateBoundingAABB(const Transform &transform);
  glm::vec3 getLocalCenter() const;

  void setMaterialOverride(bool status);

private:
  Assets &m_a;

  std::filesystem::path m_dir;

  void loadNode(const aiNode *node, const aiScene *scene);
  void loadMesh(const aiMesh *mesh);
  void loadMaterials(const aiScene *scene);

  void setVertexBoneData(Vertex &vertex, int boneId, float weight);

  static std::string resolve(const std::filesystem::path &dir,
                             const char *file) {
    std::string f{file};
    std::ranges::replace(f, '\\', '/'); // some MTLs are written on Windows
    return (dir / f).string();
  }

  void optimize(std::vector<Vertex> &vertices,
                std::vector<unsigned int> &indices);

  std::vector<std::unique_ptr<Mesh>> m_meshList{};
  std::vector<std::unique_ptr<Material>> m_materialList{};
  std::vector<GLuint> meshToTex{};
  std::map<std::string, BoneInfo> m_boneInfo;
  int m_boneCounter{0};
  MeshDesc m_desc{};
  bool m_materialOverriden{false};
  // Bounding collider
  glm::vec3 m_min{std::numeric_limits<float>::max()};
  glm::vec3 m_max{std::numeric_limits<float>::lowest()};
};
