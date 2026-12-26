#pragma once

#include "collider.hpp"

class BoundingSphere;
class AABB;

class Capsule : public Collider {
public:
  Capsule(const glm::vec3 &feet, float height, float radius);

  glm::vec3 closestPoint(const glm::vec3 &p) const;

  IntersectData intersect(const Collider &other) const override;
  IntersectData intersect(const BoundingSphere &other) const;
  IntersectData intersect(const AABB &other) const;
  IntersectData intersect(const Capsule &other) const;

  glm::vec3 getCenter() const override;
  float getHalfHeight() const;
  float getRadius() const;

  void transform(const glm::vec3 &translation) override;

private:
  glm::vec3 m_center;
  float m_half, m_radius;
};
