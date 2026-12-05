#include "texture.hpp"

namespace NoiseTex {
Texture generate2DTex(float baseFreq = 4.0f, float persistence = 0.5f,
                      int w = 128, int h = 128, bool periodic = false);
}