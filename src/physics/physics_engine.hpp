#pragma once

#include "physics_object.hpp"
#include <cstddef>
#include <vector>

class PhysicsEngine {
public:
  PhysicsEngine() = default;

  void addObject(const PhysicsObject &object);

  void simulate(float delta);

  const PhysicsObject &getObject(std::size_t index) const;
  const std::size_t getNumObjects() const;

private:
  std::vector<PhysicsObject> m_objects;
};
