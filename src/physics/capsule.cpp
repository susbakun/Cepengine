#include "capsule.hpp"
#include "aabb.hpp"
#include "bounding_sphere.hpp"

Capsule::Capsule(const glm::vec3 &feet, float height, float radius)
    : m_center{feet + glm::vec3{0.0f, height * 0.5f, 0.0f}},
      m_half{height * 0.5f - radius}, m_radius{radius} {}

glm::vec3 Capsule::closestPoint(const glm::vec3 &p) const {
  return glm::vec3{m_center.x,
                   glm::clamp(p.y, m_center.y - m_half, m_center.y + m_half),
                   m_center.z};
}

IntersectData Capsule::intersect(const Collider &other) const {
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

IntersectData Capsule::intersect(const BoundingSphere &other) const {
  const BoundingSphere self{closestPoint(other.getCenter()), m_radius};
  return self.intersect(other);
}

IntersectData Capsule::intersect(const AABB &other) const {
  const glm::vec3 boxMiddle{(other.getMinExtents() + other.getMaxExtents()) *
                            0.5f};
  const BoundingSphere self{closestPoint(boxMiddle), m_radius};
  return self.intersect(other);
}

IntersectData Capsule::intersect(const Capsule &other) const {
  const BoundingSphere self{closestPoint(other.getCenter()), m_radius};
  return self.intersect(other);
}

float Capsule::getRadius() const { return m_radius; }

glm::vec3 Capsule::getCenter() const { return m_center; }

void Capsule::transform(const glm::vec3 &translation) {
  m_center += translation;
}
