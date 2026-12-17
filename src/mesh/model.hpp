#pragma once

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <memory>
#include <string>
#include <vector>

#include "mesh.hpp"
#include "mesh_desc.hpp"
#include "texture.hpp"

class Model {
public:
  Model(const std::string &fileName,
        const MeshDesc &desc = MeshPresets::Surface);
  void renderModel() const;

  void attachInstanceBuffer(GLuint location, GLint components, GLuint vbo,
                            GLuint divisor);
  void renderInstanced(GLsizei instances) const;

private:
  void loadNode(const aiNode *node, const aiScene *scene);
  void loadMesh(const aiMesh *mesh);
  void loadMaterials(const aiScene *scene);

  std::vector<std::unique_ptr<Mesh>> m_meshList{};
  std::vector<std::unique_ptr<Texture>> m_textureList{};
  std::vector<std::unique_ptr<Texture>> m_normalMapList{};
  std::vector<std::unique_ptr<Texture>> m_heightMapList{};
  std::vector<GLuint> meshToTex{};
  MeshDesc m_desc{};
};