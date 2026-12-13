#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <vector>

struct ParticleData {
  int count;
  float lifetime;
  std::vector<float> initVel; // 3 floats per particle
  const glm::mat3 &emitterBasis;
};

struct EmitterShape {
  float coneAngle{glm::pi<float>() / 20.0f};
  float minSpeed{1.25f};
  float maxSpeed{1.5f};
};

namespace Particle {
ParticleData make(int n, float lifetime, const glm::mat3 &emitterBasis,
                  const EmitterShape &shape = {});
} // namespace Particle