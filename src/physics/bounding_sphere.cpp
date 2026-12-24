#include "bounding_sphere.hpp"

BoundingSphere::BoundingSphere(const glm::vec3 &center, const float radius)
    : m_center{center}, m_radius{radius} {}

IntersectData BoundingSphere::intersectSphere(const BoundingSphere &other) {
  float radiusDistance{m_radius + other.m_radius};
  float centerDistance{glm::length(other.m_center - m_center)};

  return IntersectData{centerDistance < radiusDistance,
                       centerDistance - radiusDistance};
}

const glm::vec3 &BoundingSphere::getCenter() const { return m_center; }

const float BoundingSphere::getRadius() const { return m_radius; }
