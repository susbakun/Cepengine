#pragma once

#include <glm/glm.hpp>

struct FrameContext {
  glm::mat4 proj, view;
  float dt;   // clamped to 0.05
  float time; // seconds since start
  int width, height;
};