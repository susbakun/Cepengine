#include "particle.hpp"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <random>

glm::mat3 Particle::makeArbitraryBasis(const glm::vec3 &dir) {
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

ParticleData Particle::makeFountainData(int n, float lifetime,
                                        const glm::mat3 &emitterBasis) {
  std::mt19937 gen{std::random_device{}()};
  std::uniform_real_distribution<float> rnd{0.0f, 1.0f};

  ParticleData d;
  d.initVel.resize(n * 3);
  d.startTime.resize(n);
  const float rate{lifetime / n};

  for (int i{}; i < n; i++) {
    const float theta{glm::mix(0.0f, glm::pi<float>() / 20.0f, rnd(gen))};
    const float phi{glm::mix(0.0f, glm::two_pi<float>(), rnd(gen))};
    glm::vec3 v{std::sin(theta) * std::cos(phi), std::cos(theta),
                std::sin(theta) * std::sin(phi)};
    const float speed{glm::mix(1.25f, 1.5f, rnd(gen))};
    v = glm::normalize(emitterBasis * v) * speed;

    d.initVel[3 * i + 0] = v.x;
    d.initVel[3 * i + 1] = v.y;
    d.initVel[3 * i + 2] = v.z;
    d.startTime[i] = rate * i; // particles are born evenly across the lifetime
  }

  return d;
}