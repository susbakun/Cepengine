#include "physics_object.hpp"
#include "collider.hpp"

PhysicsObject::PhysicsObject(std::unique_ptr<Collider> collider,
                             const glm::vec3 &velocity, float invMass)
    : m_position{collider->getCenter()}, m_velocity{velocity},
      m_collider{std::move(collider)}, m_invMass{invMass} {}

void PhysicsObject::integrate(float delta) {
  glm::vec3 displacement{m_velocity * delta};
  m_position += displacement;
  m_collider->transform(displacement);
}

const glm::vec3 &PhysicsObject::getPosition() const { return m_position; }

const glm::vec3 &PhysicsObject::getVelocity() const { return m_velocity; }

Collider *PhysicsObject::getCollider() const { return m_collider.get(); }

float PhysicsObject::getInvMass() const { return m_invMass; }

void PhysicsObject::setPosition(const glm::vec3 &position) {
  glm::vec3 displacement{position - m_position};

  m_position = position;
  m_collider->transform(displacement);
}

void PhysicsObject::setVelocity(const glm::vec3 &velocity) {
  m_velocity = velocity;
}
