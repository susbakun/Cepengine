#pragma once

#include "mesh.hpp"
#include <array>
#include <glad/gl.h>
#include <glm/glm.hpp>

class ParticleData;
class Model;

class ParticleSystem {
public:
  ParticleSystem(const ParticleData &pData);
  ~ParticleSystem();
  ParticleSystem(const ParticleSystem &) = delete;
  ParticleSystem &operator=(const ParticleSystem &) = delete;

  void update();       // caller has already bound the update program + uniforms
  void render() const; // caller has already bound the render program + uniforms
  void render(Model &model) const;

private:
  int m_count;
  int m_read{0}; // which buffer set holds the current state
  std::array<GLuint, 2> m_pos{}, m_vel{}, m_age{}, m_rot{};
  GLuint m_initVel{};
  std::array<GLuint, 2> m_feedback{}, m_updateVao{};
  std::array<Mesh, 2> m_quad; // render side: quad + instanced attributes
};