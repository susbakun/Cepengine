#include <glad/gl.h>

#include <memory>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "material.hpp"
#include "mesh.hpp"

class Skybox {
public:
  Skybox(const std::string &fileName, const std::string &extension);

  void bind_cubemap(GLSLProgram &shader) const;

  std::unique_ptr<Mesh> m_mesh{};
  GLuint m_textureId{};
};