#pragma once

#include <glm/glm.hpp>
#include <vector>

class Random;

float gauss(float x, float sigma2);
std::vector<float> build_kernel(int size, Random &rand);
glm::mat3 makeArbitraryBasis(const glm::vec3 &dir);
