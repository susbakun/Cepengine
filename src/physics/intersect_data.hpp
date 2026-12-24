#pragma once

#include <glm/glm.hpp>

class IntersectData {
public:
  IntersectData(bool isIntersecting, const glm::vec3 &direction)
      : m_isIntersecting{isIntersecting}, m_direction{direction} {};

  bool doesIntersect() const { return m_isIntersecting; };
  const glm::vec3 &getDirection() const { return m_direction; };
  const float getDistance() const { return glm::length(m_direction); }

private:
  bool m_isIntersecting;
  glm::vec3 m_direction;
};
