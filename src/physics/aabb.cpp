#include "aabb.hpp"
#include "bounding_sphere.hpp"
#include "capsule.hpp"
#include "intersect_data.hpp"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/component_wise.hpp>

AABB::AABB(const glm::vec3 &minExtents, const glm::vec3 &maxExtents)
    : m_minExtents{minExtents}, m_maxExtents{maxExtents}, Collider{TYPE_BOX} {}

IntersectData AABB::intersect(const Collider &other) const {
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

IntersectData AABB::intersect(const AABB &other) const {
  glm::vec3 distances1{other.m_minExtents - m_maxExtents};
  glm::vec3 distances2{m_minExtents - other.m_maxExtents};
  glm::vec3 distance{glm::max(distances1, distances2)};

  float maxDistance{glm::compMax(distance)};
  float penetration{-maxDistance};

  return IntersectData{maxDistance < 0.0, distance, maxDistance};
}

IntersectData AABB::intersect(const BoundingSphere &other) const {
  glm::vec3 closest{glm::clamp(other.getCenter(), m_minExtents, m_maxExtents)};
  glm::vec3 direction{other.getCenter() - closest};
  float distanceFromCenter{glm::length(direction)};
  direction /= distanceFromCenter;

  float distance{distanceFromCenter - other.getRadius()};
  float penetration{-distance};

  return IntersectData{distance < 0.0f, direction * -distance, penetration};
}

IntersectData AABB::intersect(const Capsule &other) const {
  const glm::vec3 boxMiddle{(m_minExtents + m_maxExtents) * 0.5f};
  const BoundingSphere otherSphere{other.closestPoint(boxMiddle),
                                   other.getRadius()};
  return intersect(otherSphere);
}

const glm::vec3 &AABB::getMinExtents() const { return m_minExtents; }

const glm::vec3 &AABB::getMaxExtents() const { return m_maxExtents; }

void AABB::transform(const glm::vec3 &translation) {
  m_minExtents += translation;
  m_maxExtents += translation;
}

glm::vec3 AABB::getCenter() const {
  return (m_maxExtents + m_minExtents) * 0.5f;
}
