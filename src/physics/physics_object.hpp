#pragma once

#include "collider.hpp"
#include <glm/glm.hpp>

class PhysicsObject {
public:
  PhysicsObject(std::unique_ptr<Collider> collider, const glm::vec3 &velocity);

  void integrate(float delta);

  const glm::vec3 &getPosition() const;
  const glm::vec3 &getVelocity() const;
  float getRadius() const;
  Collider *getCollider() const;

  void setVelocity(const glm::vec3 velocity);

private:
  glm::vec3 m_position;
  glm::vec3 m_velocity;
  std::unique_ptr<Collider> m_collider;
};
