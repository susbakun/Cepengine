#include "physics_engine.hpp"

void PhysicsEngine::addObject(const PhysicsObject &object) {
  m_objects.push_back(object);
}

void PhysicsEngine::simulate(float delta) {
  for (auto &obj : m_objects) {
    obj.integrate(delta);
  }
}
const PhysicsObject &PhysicsEngine::getObject(std::size_t index) const {
  return m_objects[index];
}
const std::size_t PhysicsEngine::getNumObjects() const {
  return m_objects.size();
}
