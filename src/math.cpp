#include <cmath>

#include "math.hpp"

float gauss(float x, float sigma2) {
  return std::exp(-(x * x) / (2.0f * sigma2));
}