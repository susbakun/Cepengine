#include "material.hpp"
#include "glslprogram.hpp"
#include "texture.hpp"
#include <memory>

void Material::set(const std::string &name, const glm::vec3 &v) {
  m_vec3s[name] = v;
}

void Material::set(const std::string &name, float v) { m_floats[name] = v; }

void Material::set(const std::string &name, std::shared_ptr<Texture> t) {
  m_textures[name] = t;
}

void Material::bind(GLSLProgram &shader) const {
  shader.use();

  for (const auto &[name, v] : m_vec3s)
    shader.setUniform(name, v);
  for (const auto &[name, v] : m_floats)
    shader.setUniform(name, v);
  int unit{};
  for (const auto &[name, t] : m_textures) {
    t->useTexture(unit); // glActiveTexture + bind
    shader.setUniform(name, unit++);
  }
}