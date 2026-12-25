#include "capsule.hpp"
#include "aabb.hpp"
#include "bounding_sphere.hpp"

Capsule::Capsule(const glm::vec3 &feet, float height, float radius)
    : m_center{feet + glm::vec3{0.0f, height * 0.5f, 0.0f}},
      m_half{height * 0.5f - radius}, m_radius{radius},
      Collider{Collider::Type_Capsule} {}

glm::vec3 Capsule::closestPoint(const glm::vec3 &p) const {
  return glm::vec3{m_center.x,
                   glm::clamp(p.y, m_center.y - m_half, m_center.y + m_half),
                   m_center.z};
}

IntersectData Capsule::intersect(const BoundingSphere &sphere) const {
  const BoundingSphere self{closestPoint(sphere.getCenter()), m_radius};
  return self.intersect(sphere);
}

IntersectData Capsule::intersect(const AABB &box) const {
  const glm::vec3 boxMiddle{(box.getMinExtents() + box.getMaxExtents()) * 0.5f};
  const BoundingSphere self{closestPoint(boxMiddle), m_radius};
  return self.intersect(box);
}

float Capsule::getRadius() const { return m_radius; }

glm::vec3 Capsule::getCenter() const { return m_center; }

void Capsule::transform(const glm::vec3 &translation) {
  m_center += translation;
}
