#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

class Transform {
public:
  Transform() = default;

  Transform(const glm::vec3 &position,
            const glm::quat &rotation = glm::quat{1.0f, 0.0f, 0.0f, 0.0f},
            const glm::vec3 &scale = glm::vec3{1.0f})
      : m_position{position}, m_rotation{rotation}, m_scale{scale} {}

  glm::vec3 getPosition() const { return m_position; }
  glm::vec3 getScale() const { return m_scale; }

  glm::mat4 getMatrix() const {
    glm::mat4 model{1.0f};

    model = glm::translate(model, m_position);
    model *= glm::mat4_cast(m_rotation);
    model = glm::scale(model, m_scale);

    return model;
  }

  void setPosition(const glm::vec3 position) { m_position = position; }

private:
  glm::vec3 m_position{0.0f};
  glm::quat m_rotation{1.0f, 0.0f, 0.0f, 0.0f};
  glm::vec3 m_scale{1.0f};
};
