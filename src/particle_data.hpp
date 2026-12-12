#pragma once

#include <glm/glm.hpp>
#include <vector>

struct ParticleData {
  int count;
  float lifetime;
  std::vector<float> initVel; // 3 floats per particle
  const glm::mat3 &emitterBasis;
};

namespace Particle {
ParticleData makeFountainData(int n, float lifetime,
                              const glm::mat3 &emitterBasis);
} // namespace Particle