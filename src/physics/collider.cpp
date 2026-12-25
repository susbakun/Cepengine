#include "collider.hpp"
#include "aabb.hpp"
#include "bounding_sphere.hpp"
#include "capsule.hpp"

#include <iostream>

Collider::Collider(int type) : m_type{type} {}

IntersectData Collider::intersect(const Collider &other) const {
  if (m_type == Type_Sphere && other.m_type == Type_Sphere) {
    const BoundingSphere *self{static_cast<const BoundingSphere *>(this)};
    return self->intersect(static_cast<const BoundingSphere &>(other));
  } else if (m_type == Type_AABB && other.m_type == Type_AABB) {
    const AABB *self{static_cast<const AABB *>(this)};
    return self->intersect(static_cast<const AABB &>(other));
  } else if (m_type == Type_Sphere && other.m_type == Type_AABB) {
    const BoundingSphere *self{static_cast<const BoundingSphere *>(this)};
    return self->intersect(static_cast<const AABB &>(other));
  } else if (m_type == Type_AABB && other.m_type == Type_Sphere) {
    const AABB *self{static_cast<const AABB *>(this)};
    return self->intersect(static_cast<const BoundingSphere &>(other));
  } else if (m_type == Type_Capsule && other.m_type == Type_Sphere) {
    return static_cast<const Capsule &>(*this).intersect(
        static_cast<const BoundingSphere &>(other));
  } else if (m_type == Type_Capsule && other.m_type == Type_AABB) {
    return static_cast<const Capsule &>(*this).intersect(
        static_cast<const AABB &>(other));
  } else if (other.m_type == Type_Capsule && m_type != Type_Capsule) {
    const IntersectData hit{other.intersect(*this)};
    return {hit.doesIntersect(), -hit.getDirection(),
            -hit.getPenetration()}; // flip direction
  }

  std::cerr << "Error: Collisions not implemented between specified colliders"
            << "\n";

  return IntersectData{false, glm::vec3{0.0f}, 0.0f};
}

int Collider::getType() const { return m_type; }
