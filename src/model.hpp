#pragma once

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <memory>
#include <string>
#include <vector>

#include "mesh.hpp"

class Model {
public:
  Model() = default;

  void loadModel(const std::string &fileName);
  void renderModel() const;

private:
  void loadNode(const aiNode *node, const aiScene *scene);
  void loadMesh(const aiMesh *mesh);

  std::vector<std::unique_ptr<Mesh>> m_meshList{};
};