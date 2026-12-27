#pragma once

#include "physics_object.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

class Collider;
class RayHit;
class Ray;

class PhysicsEngine {
public:
  PhysicsEngine() = default;

  std::size_t addObject(std::unique_ptr<PhysicsObject> object);

  void update(float delta);
  void simulate(float delta);
  void handleCollisions();

  bool isColliding(const Collider &collider) const;
  std::optional<RayHit> rayCast(const Ray &ray);

  PhysicsObject *getObject(std::size_t index) const;
  std::size_t getNumObjects() const;

private:
  std::vector<std::unique_ptr<PhysicsObject>> m_objects;
};
