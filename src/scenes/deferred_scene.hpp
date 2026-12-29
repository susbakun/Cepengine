#pragma once

#include "animator.hpp"
#include "assets.hpp"
#include "audio_engine.hpp"
#include "debug_draw.hpp"
#include "deferred_renderer.hpp"
#include "frame_context.hpp"
#include "material.hpp"
#include "physics_engine.hpp"
#include "scene.hpp"
#include "sound.hpp"
#include "transform.hpp"
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

class Camera;

namespace {
// Matrices
constexpr float groundY{0.0f};

const Transform teapotTransform{glm::vec3{1.5f, groundY, -4.0f}};

const Transform groundTransform{
    glm::vec3{1.5f, groundY, -4.0f},
    glm::angleAxis(glm::radians(-90.0f), glm::vec3{1.0f, 0.0f, 0.0f})};

const Transform ceilingTransform{
    glm::vec3{1.5f, 7.0f, -4.0f},
    glm::angleAxis(glm::radians(90.0f), glm::vec3{1.0f, 0.0f, 0.0f})};

const Transform dragonTransform{glm::vec3{-4.0f, 2.0f, -4.0f}};

const Transform payphoneTransform{
    glm::vec3{-8.0f, groundY, -2.0f},
    glm::angleAxis(glm::radians(90.0f), glm::vec3{0.0f, 1.0f, 0.0f}),
    glm::vec3{0.03f}};

const Transform vampireTransform{glm::vec3{-4.0f, groundY + 0.1f, -2.0f},
                                 glm::quat{1.0f, 0.0f, 0.0f, 0.0f},
                                 glm::vec3{0.8f}};

const Transform budaTransform{vampireTransform};

const Transform sphere1Transform{glm::vec3{-10.0f, 10.0f, -8.0f},
                                 glm::quat{1.0f, 0.0f, 0.0f, 0.0f},
                                 glm::vec3{0.05f}};

const Transform sphere2Transform{glm::vec3{10.0f, 10.0f, -8.0f},
                                 glm::quat{1.0f, 0.0f, 0.0f, 0.0f},
                                 glm::vec3{0.05f}};

constexpr float waterY{0.5f};
const Transform waterTransform{
    glm::vec3{1.5f, waterY, -4.0f},
    glm::angleAxis(glm::radians(-90.0f), glm::vec3{1.0f, 0.0f, 0.0f}),
    glm::vec3{10.0f}};

// constant values
constexpr glm::vec3 still{0.0f};
} // namespace

class DeferredScene : public Scene {
public:
  DeferredScene(Assets &a, PhysicsEngine &physics, AudioEngine &audioEngine,
                int w, int h);

  void update(const FrameContext &f) override;
  void render(const FrameContext &f) override;
  void drawUI() override;
  void reset() override;

private:
  void addBody(Drawable &d, std::unique_ptr<Collider> collider,
               const glm::vec3 &velocity, float inverseMass);

  void updateAnimators(float dt);
  void updateColliders(std::vector<Drawable> &drawables);
  void updateMouseRayCast(const FrameContext &f);
  void updateLights(const FrameContext &f);
  void updateSound();

  PhysicsEngine &m_physics;

  std::unique_ptr<Sound> m_sound;

  // Materials
  Material m_teapotMat;
  Material m_groundMat;
  Material m_dragonMat;
  Material m_sphereMat1;
  Material m_sphereMat2;
  Material m_waterMat;

  // Animations
  bool m_paused{false};
  float m_animSpeed{1.0f};
  float m_blendFactor{0.0f};
  Animator m_budaAnimator;

  std::vector<Drawable> m_opaque;
  std::vector<Drawable> m_transparent;
  std::vector<Drawable> m_water;

  DeferredRenderer m_renderer;

  DebugDraw m_debug;

  bool m_showColliders{false};
  std::optional<std::size_t> m_picked;

  bool m_isRaining{false};
};
