#pragma once

#include "bounding_sphere.hpp"

class Camera;
class PhysicsEngine;

class CharacterController {
public:
  CharacterController(Camera &cam, PhysicsEngine &physics);

  void move(const glm::vec3 &displacement);

private:
  Camera &m_cam;
  PhysicsEngine &m_physics;

  BoundingSphere m_collider;
};
