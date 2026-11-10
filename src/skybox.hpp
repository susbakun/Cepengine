#include <glad/gl.h>

#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "mesh.hpp"

class Skybox {
public:
  Skybox(const std::string &fileName, const std::string &extension);

  Mesh m_mesh;
  GLuint m_textureId;
};