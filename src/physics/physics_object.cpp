#include "physics_object.hpp"

PhysicsObject::PhysicsObject(const glm::vec3 position, const glm::vec3 velocity)
    : m_position{position}, m_velocity{velocity} {}

void PhysicsObject::integrate(float delta) { m_position += m_velocity * delta; }

const glm::vec3 &PhysicsObject::getPosition() const { return m_position; }

const glm::vec3 &PhysicsObject::getVelocity() const { return m_velocity; }
