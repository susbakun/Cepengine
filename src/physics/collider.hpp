#pragma once

#include "intersect_data.hpp"

#include <glm/glm.hpp>

class Collider {
public:
  enum { Type_Sphere, Type_AABB, Type_Capsule };

  Collider(int type);

  IntersectData intersect(const Collider &other) const;

  virtual void transform(const glm::vec3 &translation) = 0;

  int getType() const;
  virtual glm::vec3 getCenter() const { return glm::vec3{0.0f}; };

  virtual ~Collider() = default;

private:
  int m_type;
};
