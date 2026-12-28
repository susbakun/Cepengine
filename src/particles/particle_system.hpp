#pragma once

#include "mesh.hpp"
#include <array>
#include <glad/gl.h>
#include <glm/glm.hpp>

struct ParticleData;
class Model;
class GLSLProgram;

template <typename T>
concept InstancedGeometry =
    requires(T &g, GLuint loc, GLint comps, GLuint vbo, GLuint divisor,
             GLsizei count, GLSLProgram &shader) {
      g.attachInstanceBuffer(loc, comps, vbo, divisor);
      g.renderInstanced(count, shader);
    };

class ParticleSystem {
public:
  ParticleSystem(const ParticleData &pData);
  ~ParticleSystem();
  ParticleSystem(const ParticleSystem &) = delete;
  ParticleSystem &operator=(const ParticleSystem &) = delete;

  void update();

  // Draw one instance of `geometry` per particle: a quad, a Model, any Mesh
  template <InstancedGeometry G>
  void render(G &geometry, GLSLProgram &shader) const {
    geometry.attachInstanceBuffer(kPositionLoc, 3, m_pos[m_read], 1);
    geometry.attachInstanceBuffer(kAgeLoc, 1, m_age[m_read], 1);
    geometry.attachInstanceBuffer(kRotationLoc, 2, m_rot[m_read], 1);
    geometry.attachInstanceBuffer(kVelocityLoc, 3, m_vel[m_read], 1);
    geometry.renderInstanced(m_count, shader);
  }

private:
  // Attribute locations the render shaders read from (keep in sync with GLSL)
  static constexpr GLuint kPositionLoc{4};
  static constexpr GLuint kAgeLoc{5};
  static constexpr GLuint kRotationLoc{6};
  static constexpr GLuint kVelocityLoc{7};

  int m_count;
  int m_read{0}; // which buffer set holds the current state
  std::array<GLuint, 2> m_pos{}, m_vel{}, m_age{}, m_rot{};
  GLuint m_initVel{};
  std::array<GLuint, 2> m_feedback{}, m_updateVao{};
  std::array<Mesh, 2> m_quad; // render side: quad + instanced attributes
};
