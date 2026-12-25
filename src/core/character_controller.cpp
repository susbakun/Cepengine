#include "character_controller.hpp"
#include "camera.hpp"
#include "physics_engine.hpp"

#include <glm/glm.hpp>

CharacterController::CharacterController(Camera &cam, PhysicsEngine &physics)
    : m_cam{cam}, m_physics{physics},
      m_collider{cam.getCameraPosition(), 0.3f} {}

void CharacterController::move(const glm::vec3 &displacement) {
  if (glm::length(displacement) > 0.0f) {
    // X axis
    m_collider.transform({displacement.x, 0.0f, 0.0f});

    if (m_physics.isColliding(m_collider)) {
      m_collider.transform({-displacement.x, 0.0f, 0.0f});
    } else {
      m_cam.setPosition(m_cam.getCameraPosition() +
                        glm::vec3{displacement.x, 0.0f, 0.0f});
    }

    // Y axis
    m_collider.transform({0.0f, displacement.y, 0.0f});

    if (m_physics.isColliding(m_collider)) {
      m_collider.transform({0.0f, -displacement.y, 0.0f});
    } else {
      m_cam.setPosition(m_cam.getCameraPosition() +
                        glm::vec3{0.0f, displacement.y, 0.0f});
    }

    // X axis
    m_collider.transform({0.0f, 0.0f, displacement.z});

    if (m_physics.isColliding(m_collider)) {
      m_collider.transform({0.0f, 0.0f, -displacement.z});
    } else {
      m_cam.setPosition(m_cam.getCameraPosition() +
                        glm::vec3{0.0f, 0.0f, displacement.z});
    }
  }
}
