#include "random.hpp"
#include "texture_presets.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <random>
#include <vector>

#include "texture_helpers.hpp"

Texture buildOffsetTex(int size, int samplesU, int samplesV) {
  const int samples{samplesU * samplesV};
  std::vector<float> data(size * size * samples * 2);

  std::mt19937 gen{std::random_device{}()};
  std::uniform_real_distribution<float> jitter{-0.5f, 0.5f};

  for (int i{}; i < size; i++) {
    for (int j{}; j < size; j++) {
      for (int k{}; k < samples; k += 2) {
        int x1, y1, x2, y2;
        x1 = k % (samplesU);
        y1 = (samples - 1 - k) / samplesU;
        x2 = (k + 1) % samplesU;
        y2 = (samples - 1 - k - 1) / samplesU;

        glm::vec4 v;
        // Center on grid and jitter
        v.x = (x1 + 0.5f) + jitter(gen);
        v.y = (y1 + 0.5f) + jitter(gen);
        v.z = (x2 + 0.5f) + jitter(gen);
        v.w = (y2 + 0.5f) + jitter(gen);
        // Scale between 0 and 1
        v.x /= samplesU;
        v.y /= samplesV;
        v.z /= samplesU;
        v.w /= samplesV;
        // Wrap to disk
        int cell = ((k / 2) * size * size + j * size + i) * 4;
        data[cell + 0] = glm::sqrt(v.y) * glm::cos(glm::two_pi<float>() * v.x);
        data[cell + 1] = glm::sqrt(v.y) * glm::sin(glm::two_pi<float>() * v.x);
        data[cell + 2] = glm::sqrt(v.w) * glm::cos(glm::two_pi<float>() * v.z);
        data[cell + 3] = glm::sqrt(v.w) * glm::sin(glm::two_pi<float>() * v.z);
      }
    }
  }

  return Texture{size, size, samples / 2, data.data(),
                 TexturePresets::JitterTable};
}

Texture randDirTex(int size, Random &rand) {
  std::vector<GLfloat> randDirections(3 * size * size);
  for (std::size_t i{}; i < size * size; i++) {
    glm::vec3 v{rand.uniformCircle()};
    randDirections[i * 3 + 0] = v.x;
    randDirections[i * 3 + 1] = v.y;
    randDirections[i * 3 + 2] = v.z;
  }

  return Texture{size, size, randDirections.data(), TexturePresets::Noise};
}