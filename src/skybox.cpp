#include "skybox.hpp"
#include "glslprogram.hpp"
#include "mesh_desc.hpp"
#include "stb_image.h"
#include "texture_presets.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <string>

namespace {
std::array<std::string, 6> faceNames(const std::string &base,
                                     const std::string &ext) {
  constexpr std::array<const char *, 6> suffixes{"posx", "negx", "posy",
                                                 "negy", "posz", "negz"};
  std::array<std::string, 6> out;
  for (std::size_t i{}; i < 6; i++)
    out[i] = base + "_" + suffixes[i] + ext;
  return out;
}
} // namespace

Skybox::Skybox(const std::string &base, const std::string &extension) {
  // Cubemap
  m_texture = std::make_unique<Texture>(faceNames(base, extension),
                                        TexturePresets::Skybox);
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
void Skybox::bind_cubemap() const { m_texture->useTexture(); }
