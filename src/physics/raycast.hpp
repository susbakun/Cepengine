#pragma once

#include <cstddef>
#include <glm/glm.hpp>
#include <optional>

class Collider;

struct Ray {
  glm::vec3 origin;
  glm::vec3 dir;
};

struct RayHit {
  std::size_t body;
  float distance;
};

std::optional<float> rayCollider(const Ray &ray, const Collider &col);
