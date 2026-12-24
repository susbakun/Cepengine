#include "aabb.hpp"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/component_wise.hpp>

AABB::AABB(const glm::vec3 &minExtents, const glm::vec3 &maxExtents)
    : m_minExtents{minExtents}, m_maxExtents{maxExtents} {}

IntersectData AABB::intersectAABB(const AABB &other) const {
  glm::vec3 distances1{other.m_minExtents - m_maxExtents};
  glm::vec3 distances2{m_minExtents - other.m_maxExtents};
  glm::vec3 distance{glm::max(distances1, distances2)};

  float maxDistance{glm::compMax(distance)};

  return IntersectData{maxDistance < 0.0, maxDistance};
}

const glm::vec3 &AABB::getMinExtents() const { return m_minExtents; }

const glm::vec3 &AABB::getMaxExtents() const { return m_maxExtents; }
