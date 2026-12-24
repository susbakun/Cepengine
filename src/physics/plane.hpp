#pragma once

#include "bounding_sphere.hpp"
#include "intersect_data.hpp"
#include <glm/glm.hpp>

class Plane {
public:
  Plane(const glm::vec3 normal, const float distance);

  Plane normalize() const;
  IntersectData intersectSphere(const BoundingSphere &other) const;

  const glm::vec3 &getNormal() const;
  const float getDistance() const;

private:
  const glm::vec3 m_normal;
  const float m_distance;
};
