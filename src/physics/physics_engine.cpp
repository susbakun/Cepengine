#include "physics_engine.hpp"
#include "intersect_data.hpp"
#include "raycast.hpp"
#include <cstddef>
#include <optional>

std::size_t PhysicsEngine::addObject(std::unique_ptr<PhysicsObject> object) {
  m_objects.push_back(std::move(object));
  return m_objects.size() - 1;
}

void PhysicsEngine::update(float delta) {
  simulate(delta);
  handleCollisions();
}

void PhysicsEngine::simulate(float delta) {
  for (auto &obj : m_objects) {
    obj->integrate(delta);
  }
}

void PhysicsEngine::handleCollisions() {
  for (std::size_t i{}; i < m_objects.size(); i++) {
    for (std::size_t j{i + 1}; j < m_objects.size(); j++) {
      auto &a{m_objects[i]};
      auto &b{m_objects[j]};

      float invMassA{a->getInvMass()};
      float invMassB{b->getInvMass()};

      float totalInvMass{invMassA + invMassB};

      if (totalInvMass == 0.0f)
        continue;

      IntersectData iData{
          m_objects[i]->getCollider()->intersect(*m_objects[j]->getCollider())};

      if (!iData.doesIntersect())
        continue;

      glm::vec3 normal{glm::normalize(iData.getDirection())};

      glm::vec3 vA{a->getVelocity()};
      glm::vec3 vB{b->getVelocity()};

      glm::vec3 relativeVelocity{vB - vA};

      float speed{glm::dot(relativeVelocity, normal)};

      if (speed < 0.0f) {
        float restitution{1.0f};

        float j{-(1.0f + restitution) * speed / totalInvMass};

        glm::vec3 impulse{j * normal};

        a->setVelocity(vA - impulse * invMassA);
        b->setVelocity(vB + impulse * invMassB);
      }

      // resolve penetration
      float penetration{iData.getPenetration()};

      glm::vec3 correction{normal * (penetration / totalInvMass)};

      a->setPosition(a->getPosition() - correction * invMassA);
      b->setPosition(b->getPosition() + correction * invMassB);
    }
  }
}

bool PhysicsEngine::isColliding(const Collider &collider) const {
  for (const auto &object : m_objects) {
    IntersectData iData{collider.intersect(*object->getCollider())};

    if (iData.doesIntersect())
      return true;
  }

  return false;
}

std::optional<RayHit> PhysicsEngine::rayCast(const Ray &ray) {
  std::optional<RayHit> best;
  for (std::size_t i{}; i < m_objects.size(); i++) {
    const auto t{rayCollider(ray, *m_objects[i]->getCollider())};
    if (t && (!best || *t < best->distance))
      best = RayHit{i, *t};
  }

  return best;
}

PhysicsObject *PhysicsEngine::getObject(std::size_t index) const {
  return m_objects[index].get();
}
std::size_t PhysicsEngine::getNumObjects() const { return m_objects.size(); }
