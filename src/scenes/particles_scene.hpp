#pragma once

#include "assets.hpp"
#include "audio_engine.hpp"
#include "frame_context.hpp"
#include "glslprogram.hpp"
#include "material.hpp"
#include "math.hpp"
#include "particle_data.hpp"
#include "particle_system.hpp"
#include "scene.hpp"
#include "sound.hpp"

#include <memory>

namespace {
constexpr glm::vec3 emitterPos{0.0f, 0.0f, -4.0f};
constexpr glm::mat4 emitterMatrix{glm::translate(glm::mat4{1.0f}, emitterPos)};
} // namespace

enum class ParticleEffect { Fire, Fountain, Smoke, Teapot, Wave };

class ParticlesScene : public Scene {
public:
  explicit ParticlesScene(Assets &a, AudioEngine &audioEngine,
                          ParticleEffect effect);
  void update(const FrameContext &f) override;
  void render(const FrameContext &f) override;
  void reset() override;

private:
  Assets &m_a;
  ParticleEffect m_effect{ParticleEffect::Fire};
  std::unique_ptr<Sound> m_sound;

  // Fire
  GLSLProgram m_fireUpdate{{"shaders/basic_particle_update.vert.glsl"},
                           {"Position", "Velocity", "Age"}};
  GLSLProgram m_fireRender{
      {"shaders/fire_render.vert.glsl", "shaders/fire_render.frag.glsl"}};
  ParticleSystem m_fire{Particle::make(
      3000, 3.0f, makeArbitraryBasis(glm::vec3{0.0f, 1.0f, 0.0f}))};
  Material m_fireMat;

  // Fountain
  GLSLProgram m_fountainUpdate{{"shaders/basic_particle_update.vert.glsl"},
                               {"Position", "Velocity", "Age"}};
  GLSLProgram m_fountainRender{{"shaders/fountain_render.vert.glsl",
                                "shaders/fountain_render.frag.glsl"}};
  ParticleSystem m_fountain{Particle::make(
      10000, 3.0f, makeArbitraryBasis(glm::vec3{-1.0f, 2.0f, 0.0f}))};
  Material m_fountainMat;

  // Smoke
  GLSLProgram m_smokeUpdate{{"shaders/basic_particle_update.vert.glsl"},
                            {"Position", "Velocity", "Age"}};
  GLSLProgram m_smokeRender{
      {"shaders/smoke_render.vert.glsl", "shaders/smoke_render.frag.glsl"}};
  ParticleSystem m_smoke{Particle::make(
      3000, 5.0f, makeArbitraryBasis(glm::vec3{0.0f, 1.0f, 0.0f}))};
  Material m_smokeMat;

  // Instanced teapots
  GLSLProgram m_teapotInstanceUpdate{
      {"shaders/instanced_particle_update.vert.glsl"},
      {"Position", "Velocity", "Age", "Rotation"}};
  GLSLProgram m_teapotInstanceRender{
      {"shaders/instanced_particle_render.vert.glsl",
       "shaders/instanced_particle_render.frag.glsl"}};
  ParticleSystem m_teapotInstance{Particle::make(
      400, 10.5f, makeArbitraryBasis(glm::vec3{0.0f, 1.0f, 0.0f}))};
  Material m_teapotInstanceMat;

  // Wave
  GLSLProgram m_waveProgram{
      {"shaders/wave.vert.glsl", "shaders/phong.frag.glsl"}};
  Material m_waveMat;
};