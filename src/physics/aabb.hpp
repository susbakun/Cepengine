#pragma once

#include "intersect_data.hpp"
#include <glm/glm.hpp>

class AABB {
public:
  AABB(const glm::vec3 &minExtents, const glm::vec3 &maxExtents);

  IntersectData intersectAABB(const AABB &other) const;

  const glm::vec3 &getMinExtents() const;
  const glm::vec3 &getMaxExtents() const;

private:
  const glm::vec3 m_minExtents;
  const glm::vec3 m_maxExtents;
};
