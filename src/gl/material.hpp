#pragma once

#include "texture.hpp"

#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <string>

class GLSLProgram;

class Material {
public:
  Material() = default;

  void set(const std::string &name, const glm::vec3 &v);
  void set(const std::string &name, float v);
  void set(const std::string &name, std::shared_ptr<Texture> t);

  void bind(GLSLProgram &shader) const;

private:
  std::map<std::string, glm::vec3> m_vec3s{};
  std::map<std::string, float> m_floats{};
  std::map<std::string, std::shared_ptr<Texture>> m_textures{};
};