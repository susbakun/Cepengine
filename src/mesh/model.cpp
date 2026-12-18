#include "model.hpp"
#include "assets.hpp"
#include "check.hpp"
#include "glslprogram.hpp"
#include "material.hpp"
#include "mesh.hpp"
#include "mesh_helpers.hpp"
#include "texture.hpp"

#include <cstddef>
#include <memory>
#include <print>

#include <glm/glm.hpp>

Model::Model(const std::string &fileName, Assets &assets, const MeshDesc &desc)
    : m_a{assets}, m_desc{desc} {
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
  std::vector<GLfloat> vertices{};
  std::vector<unsigned int> indices{};

  for (std::size_t i{}; i < mesh->mNumVertices; i++) {
    auto &position{mesh->mVertices[i]};

    glm::vec3 normals{0.0f, 1.0f, 0.0f};
    if (mesh->HasNormals()) {
      auto &aiNormals{mesh->mNormals[i]};
      normals = glm::vec3{aiNormals.x, aiNormals.y, aiNormals.z};
    }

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
  m_materialList.resize(scene->mNumMaterials);

  for (std::size_t i{}; i < scene->mNumMaterials; i++) {
    m_materialList[i] = std::make_unique<Material>();

    const aiMaterial *material{scene->mMaterials[i]};

    if (material->GetTextureCount(aiTextureType_DIFFUSE)) {
      aiString path;
      if (material->GetTexture(aiTextureType_DIFFUSE, 0, &path) == AI_SUCCESS) {
        std::string texturePath{resolve(m_dir, path.C_Str())};
        m_materialList[i]->set("BaseTex",
                               std::make_shared<Texture>(texturePath));
      }
    } else {
      m_materialList[i]->set("BaseTex", m_a.whiteTex);
    }

    if (material->GetTextureCount(aiTextureType_HEIGHT)) {
      aiString path;
      if (material->GetTexture(aiTextureType_HEIGHT, 0, &path) == AI_SUCCESS) {
        std::string texturePath{resolve(m_dir, path.C_Str())};
        m_materialList[i]->set("NormalMap",
                               std::make_shared<Texture>(texturePath));
      }
    } else {
      m_materialList[i]->set("NormalMap", m_a.gnormalTex);
    }

    if (material->GetTextureCount(aiTextureType_DISPLACEMENT)) {
      aiString path;
      if (material->GetTexture(aiTextureType_DISPLACEMENT, 0, &path) ==
          AI_SUCCESS) {
        std::string texturePath{resolve(m_dir, path.C_Str())};
        m_materialList[i]->set("HeightMap",
                               std::make_shared<Texture>(texturePath));
      }
    } else {
      m_materialList[i]->set("HeightMap", m_a.whiteTex);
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
