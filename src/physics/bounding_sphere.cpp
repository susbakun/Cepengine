#include "bounding_sphere.hpp"

BoundingSphere::BoundingSphere() : Collider{Collider::Sphere} {}

BoundingSphere::BoundingSphere(const glm::vec3 &center, const float radius)
    : m_center{center}, m_radius{radius}, Collider{Collider::Sphere} {}

IntersectData
BoundingSphere::intersectSphere(const BoundingSphere &other) const {
  float radiusDistance{m_radius + other.m_radius};

  glm::vec3 direction{other.m_center - m_center};
  float centerDistance{glm::length(direction)};
  direction /= centerDistance;

  float distance{centerDistance - radiusDistance};

  return IntersectData{distance < 0.0f, direction * -distance};
}

glm::vec3 BoundingSphere::getCenter() const { return m_center; }

float BoundingSphere::getRadius() const { return m_radius; }

void BoundingSphere::transform(const glm::vec3 &translation) {
  m_center += translation;
}
