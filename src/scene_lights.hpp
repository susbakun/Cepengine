#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace SceneLights {

inline const glm::vec3 pointPos{-5.0f, 7.0f, 4.0f};
inline const glm::vec3 spotPos{-5.0f, 3.0f, 3.0f};
inline const glm::vec3 spotTarget{1.5f, 0.0f, -4.0f};

inline const glm::mat4 &spotViewProj() {
  static const glm::mat4 vp{
      glm::perspective(glm::radians(35.0f), 1.0f, 1.0f, 30.0f) *
      glm::lookAt(spotPos, spotTarget, glm::vec3{0, 1, 0})};
  return vp;
}

} // namespace SceneLights