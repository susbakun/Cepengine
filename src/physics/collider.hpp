#pragma once

#include "intersect_data.hpp"

#include <glm/glm.hpp>

class Collider {
public:
  enum { TYPE_SPHERE, TYPE_BOX, TYPE_CAPSULE };

  Collider(int type) : m_type{type} {}

  virtual IntersectData intersect(const Collider &other) const = 0;
  virtual void transform(const glm::vec3 &translation) = 0;

  int getType() const { return m_type; };
  virtual glm::vec3 getCenter() const { return glm::vec3{0.0f}; };

  virtual ~Collider() = default;

private:
  int m_type;
};
