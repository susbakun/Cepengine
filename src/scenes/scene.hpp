#pragma once

#include "frame_context.hpp"
class Scene {
public:
  virtual ~Scene() = default;
  virtual void update(const FrameContext &) {}
  virtual void render(const FrameContext &) = 0;
  virtual void drawUI() {}
  virtual void reset() {};
};