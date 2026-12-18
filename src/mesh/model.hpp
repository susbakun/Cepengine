#pragma once

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "material.hpp"
#include "mesh.hpp"
#include "mesh_desc.hpp"

struct Assets;
class GLSLProgram;

class Model {
public:
  Model(const std::string &fileName, Assets &assets,
        const MeshDesc &desc = MeshPresets::Surface);
  void renderModel(GLSLProgram &shader) const;

  void attachInstanceBuffer(GLuint location, GLint components, GLuint vbo,
                            GLuint divisor);
  void renderInstanced(GLsizei instances, GLSLProgram &shader) const;

  void setMaterialOverride(bool status);

private:
  Assets &m_a;

  std::filesystem::path m_dir;

  void loadNode(const aiNode *node, const aiScene *scene);
  void loadMesh(const aiMesh *mesh);
  void loadMaterials(const aiScene *scene);

  static std::string resolve(const std::filesystem::path &dir,
                             const char *file) {
    std::string f{file};
    std::ranges::replace(f, '\\', '/'); // some MTLs are written on Windows
    return (dir / f).string();
  }

  std::vector<std::unique_ptr<Mesh>> m_meshList{};
  std::vector<std::unique_ptr<Material>> m_materialList{};
  std::vector<GLuint> meshToTex{};
  MeshDesc m_desc{};
  bool m_materialOverriden{false};
};