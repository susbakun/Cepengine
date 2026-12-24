#pragma once

#include "collider.hpp"
#include "intersect_data.hpp"

#include <glm/glm.hpp>

class BoundingSphere : public Collider {
public:
  BoundingSphere();
  BoundingSphere(const glm::vec3 &center, const float radius);

  IntersectData intersectSphere(const BoundingSphere &other) const;

  glm::vec3 getCenter() const override;
  float getRadius() const;

  void transform(const glm::vec3 &translation) override;

  ~BoundingSphere() override = default;

private:
  glm::vec3 m_center{0.0f};
  float m_radius{0.0f};
};
