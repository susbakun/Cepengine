#include "bounding_sphere.hpp"
#include "aabb.hpp"
#include "capsule.hpp"
#include "intersect_data.hpp"

BoundingSphere::BoundingSphere() : Collider{Collider::TYPE_SPHERE} {}

BoundingSphere::BoundingSphere(const glm::vec3 &center, const float radius)
    : m_center{center}, m_radius{radius}, Collider{Collider::TYPE_SPHERE} {}

IntersectData BoundingSphere::intersect(const Collider &other) const {
  IntersectData iData{false, glm::vec3{0.0f}, 0.0f};
  if (const BoundingSphere *s = dynamic_cast<const BoundingSphere *>(&other)) {
    iData = intersect(*s);
  } else if (const AABB *b = dynamic_cast<const AABB *>(&other)) {
    iData = intersect(*b);
  } else if (const Capsule *c = dynamic_cast<const Capsule *>(&other)) {
    iData = intersect(*c);
  }
  return iData;
}

IntersectData BoundingSphere::intersect(const BoundingSphere &other) const {
  float radiusDistance{m_radius + other.m_radius};

  glm::vec3 direction{other.m_center - m_center};
  float centerDistance{glm::length(direction)};
  direction /= centerDistance;

  float distance{centerDistance - radiusDistance};
  float penetration{radiusDistance - centerDistance};

  return IntersectData{distance < 0.0f, direction * -distance, penetration};
}

IntersectData BoundingSphere::intersect(const AABB &other) const {
  glm::vec3 closest{
      glm::clamp(m_center, other.getMinExtents(), other.getMaxExtents())};
  glm::vec3 direction{closest - m_center};
  float distanceFromCenter{glm::length(direction)};
  direction /= distanceFromCenter;

  float distance{distanceFromCenter - m_radius};
  float penetration{-distance};

  return IntersectData{distance < 0.0f, direction * -distance, penetration};
}

IntersectData BoundingSphere::intersect(const Capsule &other) const {
  const BoundingSphere otherSphere{other.closestPoint(m_center),
                                   other.getRadius()};
  return intersect(otherSphere);
}

glm::vec3 BoundingSphere::getCenter() const { return m_center; }

float BoundingSphere::getRadius() const { return m_radius; }

void BoundingSphere::transform(const glm::vec3 &translation) {
  m_center += translation;
}
