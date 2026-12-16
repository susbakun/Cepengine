#pragma once

#include "texture.hpp"

#include <glm/glm.hpp>
#include <map>
#include <string>

class GLSLProgram;

class Material {
public:
  Material() = default;

  void set(const std::string &name, const glm::vec3 &v);
  void set(const std::string &name, float v);
  void set(const std::string &name, Texture *t);

  void bind(GLSLProgram &shader) const;

private:
  std::map<std::string, glm::vec3> m_vec3s{};
  std::map<std::string, float> m_floats{};
  std::map<std::string, Texture *> m_textures{};
};