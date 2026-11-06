#include "model.hpp"
#include "check.hpp"
#include "texture.hpp"
#include <cstddef>
#include <iostream>
#include <memory>
#include <print>

#include <glm/glm.hpp>

void Model::loadModel(const std::string &fileName) {
  Assimp::Importer importer;
  const aiScene *scene{
      importer.ReadFile(fileName, aiProcess_Triangulate | aiProcess_FlipUVs |
                                      aiProcess_CalcTangentSpace)};

  if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
      !scene->mRootNode) {
    std::println("Model {} failed to load {}", fileName,
                 importer.GetErrorString());
    return;
  }

  loadNode(scene->mRootNode, scene);
  loadMaterials(scene);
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
    auto &tangents{mesh->mTangents[i]};

    vertices.insert(vertices.end(), {position.x, position.y, position.z});
    vertices.insert(vertices.end(), {normals.x, normals.y, normals.z});

    if (mesh->mTextureCoords[0]) {
      auto &textureCoords{mesh->mTextureCoords[0][i]};
      vertices.insert(vertices.end(), {textureCoords.x, textureCoords.y});
    } else {
      vertices.insert(vertices.end(), {0.0f, 0.0f});
    }

    if (mesh->HasTangentsAndBitangents()) {
      const glm::vec3 n{normals.x, normals.y, normals.z};
      const glm::vec3 t{mesh->mTangents[i].x, mesh->mTangents[i].y,
                        mesh->mTangents[i].z};
      const glm::vec3 b{mesh->mBitangents[i].x, mesh->mBitangents[i].y,
                        mesh->mBitangents[i].z};
      const float w =
          glm::dot(glm::cross(n, t), b) < 0.0f ? -1.0f : 1.0f; // handedness
      vertices.insert(vertices.end(), {t.x, t.y, t.z, w});
    } else {
      vertices.insert(vertices.end(), {1.0f, 0.0f, 0.0f, 1.0f});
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
  meshToTex.push_back(mesh->mMaterialIndex);
}

void Model::loadMaterials(const aiScene *scene) {
  m_textureList.reserve(scene->mNumMaterials);
  m_normalMapList.resize(scene->mNumMaterials);

  for (std::size_t i{}; i < scene->mNumMaterials; i++) {
    const aiMaterial *material{scene->mMaterials[i]};

    if (material->GetTextureCount(aiTextureType_DIFFUSE)) {
      aiString path;
      if (material->GetTexture(aiTextureType_DIFFUSE, 0, &path) == AI_SUCCESS) {
        std::string texturePath{std::format("assets/textures/{}", path.data)};
        m_textureList[i] = std::make_unique<Texture>(texturePath);

        if (!m_textureList[i]->loadTexture()) {
          std::cerr << "Failed to load texutre at: " << texturePath << "\n";
        }
      }
    }
    if (material->GetTextureCount(aiTextureType_HEIGHT)) {
      aiString path;
      if (material->GetTexture(aiTextureType_HEIGHT, 0, &path) == AI_SUCCESS) {
        std::string texturePath{std::format("assets/textures/{}", path.data)};
        m_normalMapList[i] = std::make_unique<Texture>(texturePath);

        if (!m_normalMapList[i]->loadTexture()) {
          std::cerr << "Failed to load texutre at: " << texturePath << "\n";
        }
      }
    }
  }
}

void Model::renderModel() const {
  for (std::size_t i{}; i < m_meshList.size(); i++) {
    GLuint materialIndex{meshToTex[i]};

    if (materialIndex < m_normalMapList.size() &&
        m_normalMapList[materialIndex]) {
      m_normalMapList[materialIndex]->useTexture(GL_TEXTURE1);
    }

    if (materialIndex < m_textureList.size() && m_textureList[materialIndex]) {
      m_textureList[materialIndex]->useTexture();
    }

    m_meshList[i]->renderMesh();
  }
}