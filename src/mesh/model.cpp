#include "model.hpp"
#include "check.hpp"
#include "mesh.hpp"
#include "mesh_helpers.hpp"
#include "texture.hpp"

#include <cstddef>
#include <memory>
#include <print>

#include <glm/glm.hpp>

Model::Model(const std::string &fileName, const MeshDesc &desc) : m_desc{desc} {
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

  std::unique_ptr<Mesh> newMesh;
  if (m_desc.drawMode == GL_TRIANGLES_ADJACENCY) {
    auto adj{buildAdjacency(vertices, vertexStride, indices)};
    newMesh = std::make_unique<Mesh>(vertices, adj, m_desc);
  } else {
    newMesh = std::make_unique<Mesh>(vertices, indices, m_desc);
  }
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
        std::string texturePath{
            std::format("assets/textures/diffuse/{}", path.data)};
        m_textureList[i] = std::make_unique<Texture>(texturePath);
      }
    }
    if (material->GetTextureCount(aiTextureType_HEIGHT)) {
      aiString path;
      if (material->GetTexture(aiTextureType_HEIGHT, 0, &path) == AI_SUCCESS) {
        std::string texturePath{
            std::format("assets/textures/normal/{}", path.data)};
        m_normalMapList[i] = std::make_unique<Texture>(texturePath);
      }
    }
    if (material->GetTextureCount(aiTextureType_DISPLACEMENT)) {
      aiString path;
      if (material->GetTexture(aiTextureType_DISPLACEMENT, 0, &path) ==
          AI_SUCCESS) {
        std::string texturePath{
            std::format("assets/textures/height/{}", path.data)};
        m_heightMapList[i] = std::make_unique<Texture>(texturePath);
      }
    }
  }
}

void Model::renderModel() const {
  for (std::size_t i{}; i < m_meshList.size(); i++) {
    GLuint materialIndex{meshToTex[i]};

    if (materialIndex < m_textureList.size() && m_textureList[materialIndex]) {
      m_textureList[materialIndex]->useTexture();
    }

    if (materialIndex < m_normalMapList.size() &&
        m_normalMapList[materialIndex]) {
      m_normalMapList[materialIndex]->useTexture(1);
    }

    if (materialIndex < m_heightMapList.size() &&
        m_heightMapList[materialIndex]) {
      m_heightMapList[materialIndex]->useTexture(2);
    }

    m_meshList[i]->renderMesh();
  }
}

void Model::attachInstanceBuffer(GLuint location, GLint components, GLuint vbo,
                                 GLuint divisor) {
  for (auto &mesh : m_meshList)
    mesh->attachInstanceBuffer(location, components, vbo, divisor);
}

void Model::renderInstanced(GLsizei instances) const {
  for (std::size_t i{}; i < m_meshList.size(); i++) {
    GLuint materialIndex{meshToTex[i]};

    if (materialIndex < m_normalMapList.size() &&
        m_normalMapList[materialIndex]) {
      m_normalMapList[materialIndex]->useTexture(GL_TEXTURE1);
    }

    if (materialIndex < m_textureList.size() && m_textureList[materialIndex]) {
      m_textureList[materialIndex]->useTexture();
    }

    m_meshList[i]->renderInstanced(instances);
  }
}
