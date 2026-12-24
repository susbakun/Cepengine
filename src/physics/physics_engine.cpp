#include "physics_engine.hpp"
#include "bounding_sphere.hpp"
#include "intersect_data.hpp"
#include <cstddef>
#include <print>

std::size_t PhysicsEngine::addObject(std::unique_ptr<PhysicsObject> object) {
  m_objects.push_back(std::move(object));
  return m_objects.size() - 1;
}

void PhysicsEngine::simulate(float delta) {
  for (auto &obj : m_objects) {
    obj->integrate(delta);
  }
}

void PhysicsEngine::handleCollisions() {
  for (std::size_t i{}; i < m_objects.size(); i++) {
    for (std::size_t j{i + 1}; j < m_objects.size(); j++) {
      IntersectData iData{
          m_objects[i]->getCollider()->intersect(*m_objects[j]->getCollider())};

      if (iData.doesIntersect()) {
        glm::vec3 normal{glm::normalize(iData.getDirection())};

        glm::vec3 vA{m_objects[i]->getVelocity()};
        glm::vec3 vB{m_objects[j]->getVelocity()};

        glm::vec3 relativeVelocity{vB - vA};

        float speed{glm::dot(relativeVelocity, normal)};

        // Already separating
        if (speed >= 0.0f)
          continue;

        glm::vec3 impulse{-speed * normal};

        m_objects[i]->setVelocity(vA - impulse);
        m_objects[j]->setVelocity(vB + impulse);
      }
    }
  }
}

const PhysicsObject *PhysicsEngine::getObject(std::size_t index) const {
  return m_objects[index].get();
}
std::size_t PhysicsEngine::getNumObjects() const { return m_objects.size(); }
