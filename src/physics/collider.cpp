#include "collider.hpp"
#include "bounding_sphere.hpp"
#include <iostream>

Collider::Collider(int type) : m_type{type} {}

IntersectData Collider::intersect(const Collider &other) const {
  if (m_type == Sphere && other.m_type == Sphere) {
    const BoundingSphere *self{static_cast<const BoundingSphere *>(this)};
    return self->intersectSphere(static_cast<const BoundingSphere &>(other));
  }

  std::cerr << "Error: Collisions not implemented between specified colliders"
            << "\n";

  return IntersectData{false, glm::vec3{0.0f}};
}

int Collider::getType() const { return m_type; }
