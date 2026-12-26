#pragma once

#include "glslprogram.hpp"
#include "physics_engine.hpp"

class DebugDraw {
public:
  DebugDraw();

  void draw(const PhysicsEngine &physics, const glm::mat4 &viewProj);

private:
  GLSLProgram m_program{{"shaders/debug.vert.glsl", "shaders/debug.frag.glsl"}};
  GLuint m_vao, m_vbo;
};
