#pragma once

#include "collider.hpp"

#include <glm/glm.hpp>

class AABB;
class Capsule;

class BoundingSphere : public Collider {
public:
  BoundingSphere();
  BoundingSphere(const glm::vec3 &center, const float radius);

  IntersectData intersect(const Collider &other) const override;
  IntersectData intersect(const BoundingSphere &other) const;
  IntersectData intersect(const AABB &other) const;
  IntersectData intersect(const Capsule &other) const;

  glm::vec3 getCenter() const override;
  float getRadius() const;

  void transform(const glm::vec3 &translation) override;

  ~BoundingSphere() override = default;

private:
  glm::vec3 m_center{0.0f};
  float m_radius{0.0f};
};
