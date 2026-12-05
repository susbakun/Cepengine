#include <glm/gtc/noise.hpp>
#include <vector>

#include "noise_tex.hpp"
#include "texture.hpp"
#include "texture_presets.hpp"

Texture NoiseTex::generate2DTex(float baseFreq, float persistence, int w, int h,
                                bool periodic) {
  std::vector<GLubyte> data(w * h * 4);

  float xFactor = 1.0f / (w - 1);
  float yFactor = 1.0f / (h - 1);

  for (int row{}; row < h; row++) {
    for (int col{}; col < w; col++) {
      float x{xFactor * col};
      float y{yFactor * row};
      float sum{0.0f};
      float freq{baseFreq};
      float persist{persistence};
      // Compute the sum of each octave
      for (int oct{}; oct < 4; oct++) {
        glm::vec2 p{x * freq, y * freq};
        float val{0.0f};
        if (periodic) {
          val = glm::perlin(p, glm::vec2{freq}) * persist;
        } else {
          val = glm::perlin(p) * persist;
        }

        sum += val;
        float result{(sum + 1.0f) / 2.0f};

        // Clamp strictly between 0 and 1
        result = result > 1.0f ? 1.0f : result;
        result = result < 0.0f ? 0.0f : result;

        // Store in texture buffer
        data[(row * w + col) * 4 + oct] = static_cast<GLubyte>(result * 255.0f);
        freq *= 2.0f;           // Double the frequency
        persist *= persistence; // Next power of b
      }
    }
  }

  return Texture{w, h, data.data(), TexturePresets::Data};
}