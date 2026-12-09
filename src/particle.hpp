#pragma once

#include <glm/glm.hpp>
#include <vector>

class Random;

struct ParticleData {
  std::vector<float> initVel;   // 3 floats per particle
  std::vector<float> startTime; // 1 float per particle
};

namespace Particle {
glm::mat3 makeArbitraryBasis(const glm::vec3 &dir);
ParticleData makeFountainData(int n, float lifetime,
                              const glm::mat3 &emitterBasis);
}; // namespace Particle