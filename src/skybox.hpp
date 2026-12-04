#include <glad/gl.h>

#include <memory>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "mesh.hpp"
#include "texture.hpp"

class Skybox {
public:
  Skybox(const std::string &base, const std::string &extension);

  void bind_cubemap() const;

  std::unique_ptr<Mesh> m_mesh{};
  std::unique_ptr<Texture> m_texture{};
};