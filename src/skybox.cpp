#include "skybox.hpp"
#include "glslprogram.hpp"
#include "mesh_desc.hpp"
#include "stb_image.h"

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>

Skybox::Skybox(const std::string &fileName, const std::string &extension) {
  glGenTextures(1, &m_textureId);
  glBindTexture(GL_TEXTURE_CUBE_MAP, m_textureId);

  const std::array<std::string, 6> suffixes{"posx", "negx", "posy",
                                            "negy", "posz", "negz"};

  GLint width, height, bitDepth;
  for (std::size_t i{}; i < 6; i++) {
    const std::string file{fileName + "_" + suffixes[i] + extension};
    unsigned char *textData{
        stbi_load(file.c_str(), &width, &height, &bitDepth, 0)};

    if (!textData) {
      std::cerr << "Failed to find: " << file << "\n";
      return;
    }
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, width, height,
                 0, GL_RGB, GL_UNSIGNED_BYTE, textData);
    stbi_image_free(textData);
  }
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  // clang-format off
  const std::vector<unsigned int> skyboxIndices = {
        // front
        0, 1, 2,   2, 1, 3,
        // right
        2, 3, 5,   5, 3, 7,
        // back
        5, 7, 4,   4, 7, 6,
        // left
        4, 6, 0,   0, 6, 1,
        // top
        4, 0, 5,   5, 0, 2,
        // bottom
        1, 6, 3,   3, 6, 7
  };

  const std::vector<float> skyboxVertices = {
        // position            the rest is unused (all zeros)
        -1.0f,  1.0f, -1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // 0
        -1.0f, -1.0f, -1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // 1
        1.0f,  1.0f, -1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // 2
        1.0f, -1.0f, -1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // 3
        -1.0f,  1.0f,  1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // 4
        1.0f,  1.0f,  1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // 5
        -1.0f, -1.0f,  1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // 6
        1.0f, -1.0f,  1.0f,   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f   // 7
  };
  // clang-format on

  m_mesh = std::make_unique<Mesh>(skyboxVertices, skyboxIndices,
                                  MeshPresets::Surface);
}
void Skybox::bind_cubemap(GLSLProgram &shader) const {
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_CUBE_MAP, m_textureId);
  shader.setUniform("SkyBoxTex", 0);
}
