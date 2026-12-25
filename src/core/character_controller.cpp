#include "character_controller.hpp"
#include "camera.hpp"
#include "physics_engine.hpp"

#include <glm/glm.hpp>

CharacterController::CharacterController(Camera &cam, PhysicsEngine &physics)
    : m_cam{cam}, m_physics{physics},
      m_collider{cam.getCameraPosition(), 0.3f} {}

void CharacterController::move(const glm::vec3 &displacement) {
  if (glm::length(displacement) > 0.0f) {
    glm::vec3 newPos{m_cam.getCameraPosition() + displacement};
    m_cam.setPosition(newPos);
  }
}
