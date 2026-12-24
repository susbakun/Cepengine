#pragma once

#include <glm/glm.hpp>

class PhysicsObject {
public:
  PhysicsObject(const glm::vec3 position, const glm::vec3 velocity);

  void integrate(float delta);

  const glm::vec3 &getPosition() const;
  const glm::vec3 &getVelocity() const;

private:
  glm::vec3 m_position;
  glm::vec3 m_velocity;
};
