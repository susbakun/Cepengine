#pragma once

#include "intersect_data.hpp"

#include <glm/glm.hpp>

class BoundingSphere {
public:
  BoundingSphere() = default;
  BoundingSphere(const glm::vec3 &center, const float radius);

  IntersectData intersectSphere(const BoundingSphere &other) const;

  const glm::vec3 &getCenter() const;
  float getRadius() const;

private:
  glm::vec3 m_center{0.0f};
  float m_radius{0.0f};
};
