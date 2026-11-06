#pragma once

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <memory>
#include <string>
#include <vector>

#include "mesh.hpp"
#include "texture.hpp"

class Model {
public:
  Model() = default;

  void loadModel(const std::string &fileName);
  void renderModel() const;

private:
  void loadNode(const aiNode *node, const aiScene *scene);
  void loadMesh(const aiMesh *mesh);
  void loadMaterials(const aiScene *scene);

  std::vector<std::unique_ptr<Mesh>> m_meshList{};
  std::vector<std::unique_ptr<Texture>> m_textureList{};
  std::vector<std::unique_ptr<Texture>> m_normalMapList{};
  std::vector<GLuint> meshToTex{};
};