#pragma once

#include "texture.hpp"

class Random;

Texture buildOffsetTex(int size, int samplesU, int samplesV);
Texture randDirTex(int size, Random &rand);