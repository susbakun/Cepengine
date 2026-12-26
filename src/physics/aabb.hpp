#pragma once

#include "collider.hpp"
#include "intersect_data.hpp"
#include <glm/glm.hpp>

class BoundingSphere;
class Capsule;

class AABB : public Collider {
public:
  AABB(const glm::vec3 &minExtents, const glm::vec3 &maxExtents);

  IntersectData intersect(const Collider &other) const override;
  IntersectData intersect(const AABB &other) const;
  IntersectData intersect(const BoundingSphere &other) const;
  IntersectData intersect(const Capsule &other) const;

  const glm::vec3 &getMinExtents() const;
  const glm::vec3 &getMaxExtents() const;

  void transform(const glm::vec3 &translation) override;
  glm::vec3 getCenter() const override;

  ~AABB() override = default;

private:
  glm::vec3 m_minExtents;
  glm::vec3 m_maxExtents;
};
