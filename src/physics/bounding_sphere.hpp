#pragma once

#include "intersect_data.hpp"

#include <glm/glm.hpp>

class BoundingSphere {
public:
  BoundingSphere(const glm::vec3 &center, const float radius);

  IntersectData intersectSphere(const BoundingSphere &other);

  const glm::vec3 &getCenter() const;
  const float getRadius() const;

private:
  const glm::vec3 m_center;
  const float m_radius;
};
