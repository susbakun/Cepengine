#pragma once

#include <glm/glm.hpp>

class IntersectData {
public:
  IntersectData(bool isIntersecting, const glm::vec3 &direction,
                float penetration)
      : m_isIntersecting{isIntersecting}, m_direction{direction},
        m_penetration{penetration} {};

  bool doesIntersect() const { return m_isIntersecting; };
  const glm::vec3 &getDirection() const { return m_direction; };
  float getDistance() const { return glm::length(m_direction); }
  float getPenetration() const { return m_penetration; }

private:
  bool m_isIntersecting;
  glm::vec3 m_direction;
  float m_penetration;
};
