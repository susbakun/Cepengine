#pragma once

#include <glm/glm.hpp>

class Material {
public:
  Material(const glm::vec3 &ka, const glm::vec3 &kd, const glm::vec3 &ks,
           float shininess)
      : m_ka{ka}, m_kd{kd}, m_ks{ks}, m_shininess{shininess} {};

  glm::vec3 m_ka;
  glm::vec3 m_kd;
  glm::vec3 m_ks;
  float m_shininess;
};