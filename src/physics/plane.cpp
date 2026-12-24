#include "plane.hpp"
#include <cstdlib>

Plane::Plane(const glm::vec3 normal, const float distance)
    : m_normal{normal}, m_distance{distance} {}

Plane Plane::normalize() const {
  float magnitude{glm::length(m_normal)};

  return Plane{m_normal / magnitude, m_distance / magnitude};
}

IntersectData Plane::intersectSphere(const BoundingSphere &other) const {
  float distanceFromSphereCenter{
      std::abs(glm::dot(m_normal, other.getCenter()) + m_distance)};
  float distanceFromSphere{distanceFromSphereCenter - other.getRadius()};

  return IntersectData{distanceFromSphere < 0.0, m_normal * distanceFromSphere};
}

const glm::vec3 &Plane::getNormal() const { return m_normal; }

const float Plane::getDistance() const { return m_distance; }
