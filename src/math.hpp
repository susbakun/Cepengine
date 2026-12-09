#pragma once

#include <vector>

class Random;

float gauss(float x, float sigma2);
std::vector<float> build_kernel(int size, Random &rand);