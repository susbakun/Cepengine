#include "bounding_sphere.hpp"
#include "aabb.hpp"

BoundingSphere::BoundingSphere() : Collider{Collider::Type_Sphere} {}

BoundingSphere::BoundingSphere(const glm::vec3 &center, const float radius)
    : m_center{center}, m_radius{radius}, Collider{Collider::Type_Sphere} {}

IntersectData
BoundingSphere::intersectSphere(const BoundingSphere &other) const {
  float radiusDistance{m_radius + other.m_radius};

  glm::vec3 direction{other.m_center - m_center};
  float centerDistance{glm::length(direction)};
  direction /= centerDistance;

  float distance{centerDistance - radiusDistance};
  float penetration{radiusDistance - centerDistance};

  return IntersectData{distance < 0.0f, direction * -distance, penetration};
}

IntersectData BoundingSphere::intersectAABB(const AABB &other) const {
  glm::vec3 closest{
      glm::clamp(m_center, other.getMinExtents(), other.getMaxExtents())};
  glm::vec3 direction{closest - m_center};
  float distanceFromCenter{glm::length(direction)};
  direction /= distanceFromCenter;

  float distance{distanceFromCenter - m_radius};
  float penetration{-distance};

  return IntersectData{distance < 0.0f, direction * -distance, penetration};
}

glm::vec3 BoundingSphere::getCenter() const { return m_center; }

float BoundingSphere::getRadius() const { return m_radius; }

void BoundingSphere::transform(const glm::vec3 &translation) {
  m_center += translation;
}
