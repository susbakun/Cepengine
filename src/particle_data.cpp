#include "particle_data.hpp"

#include <cmath>
#include <glm/gtc/constants.hpp>
#include <random>
#include <vector>

ParticleData Particle::makeFountainData(int n, float lifetime,
                                        const glm::mat3 &emitterBasis) {
  std::mt19937 gen{std::random_device{}()};
  std::uniform_real_distribution<float> rnd{0.0f, 1.0f};

  std::vector<float> initVel;
  initVel.resize(n * 3);
  const float rate{lifetime / n};

  for (int i{}; i < n; i++) {
    const float theta{glm::mix(0.0f, glm::pi<float>() / 20.0f, rnd(gen))};
    const float phi{glm::mix(0.0f, glm::two_pi<float>(), rnd(gen))};
    glm::vec3 v{std::sin(theta) * std::cos(phi), std::cos(theta),
                std::sin(theta) * std::sin(phi)};
    const float speed{glm::mix(1.25f, 1.5f, rnd(gen))};
    v = glm::normalize(emitterBasis * v) * speed;

    initVel[3 * i + 0] = v.x;
    initVel[3 * i + 1] = v.y;
    initVel[3 * i + 2] = v.z;
  }

  return ParticleData{n, lifetime, initVel, emitterBasis};
}