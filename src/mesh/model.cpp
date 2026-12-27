#include "model.hpp"
#include "aabb.hpp"
#include "assets.hpp"
#include "assimp_helpers.hpp"
#include "bone_info.hpp"
#include "bounding_sphere.hpp"
#include "check.hpp"
#include "glslprogram.hpp"
#include "material.hpp"
#include "mesh.hpp"
#include "mesh_helpers.hpp"
#include "meshoptimizer.h"
#include "texture.hpp"
#include "texture_presets.hpp"
#include "transform.hpp"

#include <cstddef>
#include <memory>
#include <print>

#include <glm/glm.hpp>
#include <string>

Model::Model(const std::string &fileName, Assets &assets, const MeshDesc &desc)
    : m_a{assets}, m_desc{desc} {
  Assimp::Importer importer;
  const aiScene *scene{
      importer.ReadFile(fileName, aiProcess_Triangulate | aiProcess_FlipUVs |
                                      aiProcess_CalcTangentSpace |
                                      aiProcess_JoinIdenticalVertices)};

  if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
      !scene->mRootNode) {
    std::println("Model {} failed to load {}", fileName,
                 importer.GetErrorString());
    return;
  }

  m_dir = std::filesystem::path(fileName).parent_path();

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
  std::vector<Vertex> vertices(mesh->mNumVertices);
  std::vector<unsigned int> indices{};

  for (std::size_t i{}; i < mesh->mNumVertices; i++) {
    auto &vertex{vertices[i]};

    vertex.position = AssimpHelpers::getGLMVec(mesh->mVertices[i]);

    m_min = glm::min(m_min, vertex.position);
    m_max = glm::max(m_max, vertex.position);

    if (mesh->HasNormals()) {
      vertex.normal = AssimpHelpers::getGLMVec(mesh->mNormals[i]);
    }

    if (mesh->HasTextureCoords(0)) {
      auto &uv = mesh->mTextureCoords[0][i];
      vertex.texCoords = glm::vec2{uv.x, uv.y};
    }

    if (mesh->HasTangentsAndBitangents()) {
      glm::vec3 t = AssimpHelpers::getGLMVec(mesh->mTangents[i]);
      glm::vec3 b = AssimpHelpers::getGLMVec(mesh->mBitangents[i]);
      float w = glm::dot(glm::cross(vertex.normal, t), b) < 0.0f ? -1.0f : 1.0f;
      vertex.tangent = glm::vec4{t, w};
    }
  }

  for (int boneIdx{}; boneIdx < mesh->mNumBones; boneIdx++) {
    const aiBone *bone = mesh->mBones[boneIdx];

    int boneId = -1;
    std::string boneName{mesh->mBones[boneIdx]->mName.C_Str()};
    if (m_boneInfo.find(boneName) == m_boneInfo.end()) {
      BoneInfo newBoneInfo;
      newBoneInfo.id = m_boneCounter;
      newBoneInfo.offset = AssimpHelpers::convertMatrixToGLMFormat(
          mesh->mBones[boneIdx]->mOffsetMatrix);
      m_boneInfo[boneName] = newBoneInfo;
      boneId = m_boneCounter;
      m_boneCounter++;
    } else {
      boneId = m_boneInfo[boneName].id;
    }
    assert(boneId != -1);

    auto weights{mesh->mBones[boneIdx]->mWeights};
    int numWeights{static_cast<int>(mesh->mBones[boneIdx]->mNumWeights)};

    for (int weightIdx{}; weightIdx < numWeights; weightIdx++) {
      const auto &weight = bone->mWeights[weightIdx];
      unsigned int vertexId{weights[weightIdx].mVertexId};
      assert(vertexId < vertices.size());
      setVertexBoneData(vertices[vertexId], boneId, weight.mWeight);
    }
  }

  for (std::size_t i{}; i < mesh->mNumFaces; i++) {
    const aiFace face{mesh->mFaces[i]};
    for (std::size_t j{}; j < face.mNumIndices; j++) {
      indices.push_back(face.mIndices[j]);
    }
  }

  optimize(vertices, indices);

  std::unique_ptr<Mesh> newMesh;
  if (m_desc.drawMode == GL_TRIANGLES_ADJACENCY) {
    auto adj{buildAdjacency(vertices, indices)};
    newMesh = std::make_unique<Mesh>(vertices, adj, m_desc);
  } else {
    newMesh = std::make_unique<Mesh>(vertices, indices, m_desc);
  }
  checkGL("after creating mesh");

  m_meshList.push_back(std::move(newMesh));
  meshToTex.push_back(mesh->mMaterialIndex);
}

void Model::loadMaterials(const aiScene *scene) {
  m_materialList.resize(scene->mNumMaterials);

  for (std::size_t i{}; i < scene->mNumMaterials; i++) {
    m_materialList[i] = std::make_unique<Material>();

    const aiMaterial *material{scene->mMaterials[i]};

    if (material->GetTextureCount(aiTextureType_DIFFUSE)) {
      aiString path;
      if (material->GetTexture(aiTextureType_DIFFUSE, 0, &path) == AI_SUCCESS) {
        std::string texturePath{resolve(m_dir, path.C_Str())};
        m_materialList[i]->set(
            "BaseTex",
            std::make_shared<Texture>(texturePath, TexturePresets::Diffuse));
      }
    } else {
      m_materialList[i]->set("BaseTex", m_a.whiteTex);
    }

    // Some fomats use NORMALS for normal map and some use HEIGHT
    const auto normalType{material->GetTextureCount(aiTextureType_NORMALS)
                              ? aiTextureType_NORMALS
                              : aiTextureType_HEIGHT};
    if (material->GetTextureCount(normalType)) {
      aiString path;
      if (material->GetTexture(normalType, 0, &path) == AI_SUCCESS) {
        std::string texturePath{resolve(m_dir, path.C_Str())};
        m_materialList[i]->set(
            "NormalMap",
            std::make_shared<Texture>(texturePath, TexturePresets::Data));
      }
    } else {
      m_materialList[i]->set("NormalMap", m_a.gnormalTex);
    }

    if (material->GetTextureCount(aiTextureType_DISPLACEMENT)) {
      aiString path;
      if (material->GetTexture(aiTextureType_DISPLACEMENT, 0, &path) ==
          AI_SUCCESS) {
        std::string texturePath{resolve(m_dir, path.C_Str())};
        m_materialList[i]->set(
            "HeightMap",
            std::make_shared<Texture>(texturePath, TexturePresets::Data));
      }
    } else {
      m_materialList[i]->set("HeightMap", m_a.whiteTex);
    }

    if (material->GetTextureCount(aiTextureType_SPECULAR)) {
      aiString path;
      if (material->GetTexture(aiTextureType_SPECULAR, 0, &path) ==
          AI_SUCCESS) {
        std::string texturePath{resolve(m_dir, path.C_Str())};
        m_materialList[i]->set(
            "SpecularMap",
            std::make_shared<Texture>(texturePath, TexturePresets::Data));
      }
    } else {
      m_materialList[i]->set("SpecularMap", m_a.whiteTex);
    }

    aiColor3D diffuse{1.0f, 1.0f, 1.0f};
    aiColor3D specular{1.0f, 1.0f, 1.0f};
    float opacity{1.0f};
    float shininess{32.0f};

    material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
    material->Get(AI_MATKEY_OPACITY, opacity);
    material->Get(AI_MATKEY_SHININESS, shininess);

    m_materialList[i]->set("Material.K",
                           glm::vec3{diffuse.r, diffuse.g, diffuse.b});
    m_materialList[i]->set("Material.Alpha", opacity);
    m_materialList[i]->set("Material.Shininess", shininess);
  }
}

void Model::setVertexBoneData(Vertex &vertex, int boneId, float weight) {
  for (int i{}; i < 4; i++) {
    if (vertex.boneIds[i] < 0) {
      vertex.boneIds[i] = boneId;
      vertex.weights[i] = weight;
      break;
    }
  }
}

void Model::optimize(std::vector<Vertex> &vertices,
                     std::vector<unsigned int> &indices) {
  meshopt_optimizeVertexCache(indices.data(), indices.data(), indices.size(),
                              vertices.size());

  meshopt_optimizeOverdraw(indices.data(), indices.data(), indices.size(),
                           &vertices[0].position.x, vertices.size(),
                           sizeof(Vertex), 1.05f);

  const std::size_t vertexCount{meshopt_optimizeVertexFetch(
      vertices.data(), indices.data(), indices.size(), vertices.data(),
      vertices.size(), sizeof(Vertex))};

  vertices.resize(vertexCount);
}

BoundingSphere Model::calculateBoundingSphere(const Transform &transform) {
  glm::vec3 offset = getLocalCenter() * transform.getScale();
  glm::vec3 center{transform.getPosition() + offset};
  // Sphere radius = largest half-width of the model's bounding box.
  // Don't use length(halfSize): that reaches the box corners, which makes
  // a ball's sphere ~1.73x too big, so balls bounce before they touch.
  const glm::vec3 halfSize{(m_max - m_min) * 0.5f * transform.getScale()};
  const float radius{std::max({halfSize.x, halfSize.y, halfSize.z})};

  return BoundingSphere{center, radius};
}

AABB Model::calculateBoundingAABB(const Transform &transform) {
  glm::mat4 modelMatrix{transform.getMatrix()};

  glm::vec3 newMin{std::numeric_limits<float>::max()};
  glm::vec3 newMax{std::numeric_limits<float>::lowest()};

  for (int x = 0; x < 2; ++x) {
    for (int y = 0; y < 2; ++y) {
      for (int z = 0; z < 2; ++z) {
        glm::vec3 corner{x ? m_max.x : m_min.x, y ? m_max.y : m_min.y,
                         z ? m_max.z : m_min.z};

        glm::vec3 worldCorner{modelMatrix * glm::vec4{corner, 1.0f}};

        newMin = glm::min(newMin, worldCorner);
        newMax = glm::max(newMax, worldCorner);
      }
    }
  }

  return AABB{newMin, newMax};
}

glm::vec3 Model::getLocalCenter() const { return (m_max + m_min) * 0.5f; }

void Model::setMaterialOverride(bool status) { m_materialOverriden = status; }

void Model::renderModel(GLSLProgram &shader) const {
  for (std::size_t i{}; i < m_meshList.size(); i++) {
    const GLuint materialIndex = meshToTex[i];

    if (!m_materialOverriden) {
      if (materialIndex < m_materialList.size()) {
        m_materialList[materialIndex].get()->bind(shader);
      }
    }

    m_meshList[i]->renderMesh();
  }
}

void Model::attachInstanceBuffer(GLuint location, GLint components, GLuint vbo,
                                 GLuint divisor) {
  for (auto &mesh : m_meshList)
    mesh->attachInstanceBuffer(location, components, vbo, divisor);
}

void Model::renderInstanced(GLsizei instances, GLSLProgram &shader) const {
  for (std::size_t i{}; i < m_meshList.size(); i++) {
    const GLuint materialIndex = meshToTex[i];

    if (!m_materialOverriden) {
      if (materialIndex < m_materialList.size()) {
        m_materialList[materialIndex].get()->bind(shader);
      }
    }

    m_meshList[i]->renderInstanced(instances, shader);
  }
}

std::map<std::string, BoneInfo> &Model::getBoneInfoMap() { return m_boneInfo; }

int &Model::getBoneCount() { return m_boneCounter; }
