#pragma once

#include <glm/glm.hpp>
#include <vector>

#include "random.hpp"

inline constexpr float gauss(float x, float sigma2) {
  return std::exp(-(x * x) / (2.0f * sigma2));
}

inline constexpr std::vector<float> build_kernel(int size, Random &rand) {
  std::vector<float> kern(3 * size);
  for (std::size_t i{}; i < size; i++) {
    glm::vec3 randDir{rand.uniformHemisphere()};
    float scale{static_cast<float>(i * i) / (size * size)};
    randDir *= glm::mix(0.1f, 1.0f, scale);

    kern[i * 3 + 0] = randDir.x;
    kern[i * 3 + 1] = randDir.y;
    kern[i * 3 + 2] = randDir.z;
  }

  return kern;
}

inline constexpr glm::mat3 makeArbitraryBasis(const glm::vec3 &dir) {
  glm::mat3 basis;
  glm::vec3 u, v, n;
  v = dir;
  n = glm::cross(glm::vec3(1, 0, 0), v);
  if (glm::length(n) < 0.00001f) {
    n = glm::cross(glm::vec3(0, 1, 0), v);
  }
  u = glm::cross(v, n);
  basis[0] = glm::normalize(u);
  basis[1] = glm::normalize(v);
  basis[2] = glm::normalize(n);
  return basis;
}
