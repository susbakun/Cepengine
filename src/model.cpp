#include "model.hpp"
#include "check.hpp"
#include <cstddef>
#include <memory>
#include <print>

void Model::loadModel(const std::string &fileName) {
  Assimp::Importer importer;
  const aiScene *scene{importer.ReadFile(
      fileName, aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                    aiProcess_JoinIdenticalVertices)};
  if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
      !scene->mRootNode) {
    std::println("Model {} failed to load {}", fileName,
                 importer.GetErrorString());
    return;
  }

  // TODO: load materials

  loadNode(scene->mRootNode, scene);
}

void Model::loadNode(const aiNode *node, const aiScene *scene) {
  for (std::size_t i{}; i < node->mNumMeshes; i++) {
    loadMesh(scene->mMeshes[node->mMeshes[i]]);
  }

  for (std::size_t i{}; i < node->mNumChildren; i++) {
    loadNode(node->mChildren[i], scene);
  }
}

void Model::loadMesh(const aiMesh *mesh) {
  std::vector<GLfloat> vertices{};
  std::vector<unsigned int> indices{};

  for (std::size_t i{}; i < mesh->mNumVertices; i++) {
    auto &position{mesh->mVertices[i]};
    auto &normals{mesh->mNormals[i]};

    vertices.insert(vertices.end(), {position.x, position.y, position.z});
    vertices.insert(vertices.end(), {normals.x, normals.y, normals.z});

    if (mesh->mTextureCoords[0]) {
      auto &textureCoords{mesh->mTextureCoords[0][i]};
      vertices.insert(vertices.end(), {textureCoords.x, textureCoords.y});
    } else {
      vertices.insert(vertices.end(), {0.0f, 0.0f});
    }
  }

  for (std::size_t i{}; i < mesh->mNumFaces; i++) {
    const aiFace face{mesh->mFaces[i]};
    for (std::size_t j{}; j < face.mNumIndices; j++) {
      indices.push_back(face.mIndices[j]);
    }
  }

  auto newMesh{std::make_unique<Mesh>()};
  newMesh->createMesh(vertices, indices);
  checkGL("after creating mesh");

  m_meshList.push_back(std::move(newMesh));
}

void Model::renderModel() const {
  for (std::size_t i{}; i < m_meshList.size(); i++) {

    m_meshList[i]->renderMesh();
  }
}