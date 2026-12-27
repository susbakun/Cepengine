#pragma once

#include <glm/glm.hpp>

struct CameraContext {
  glm::mat4 proj, view;
  glm::vec3 pos, front, up;
};

struct FrameContext {
  CameraContext cc;
  float dt;   // clamped to 0.05
  float time; // seconds since start
  int width, height;
  bool uiMode;
};
