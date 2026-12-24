#pragma once

#include "animator.hpp"
#include "assets.hpp"
#include "deferred_renderer.hpp"
#include "frame_context.hpp"
#include "material.hpp"
#include "physics_engine.hpp"
#include "scene.hpp"

class Camera;

namespace {

// Matrices
constexpr float groundY{0.0f}; // height of the teapot's base
constexpr glm::mat4 teapotMatrix{
    glm::translate(glm::mat4{1.0f}, glm::vec3{1.5f, 0.0f, -4.0f})};
const glm::mat4 groundMatrix{
    glm::translate(glm::mat4{1.0f}, glm::vec3{1.5f, groundY, -4.0f}) *
    glm::rotate(glm::mat4{1.0f}, glm::radians(-90.0f),
                glm::vec3{1.0f, 0.0f, 0.0f})};
const glm::mat4 ceilingMatrix{
    glm::translate(glm::mat4{1.0f}, glm::vec3{1.5f, 7.0f, -4.0f}) *
    glm::rotate(glm::mat4{1.0f}, glm::radians(90.0f),
                glm::vec3{1.0f, 0.0f, 0.0f})};
constexpr glm::mat4 dragonMatrix{
    glm::translate(glm::mat4{1.0f}, glm::vec3{-4.0f, 2.0f, -4.0f})};
const glm::mat4 payphoneMatrix{
    glm::translate(glm::mat4{1.0f}, glm::vec3{-8.0f, groundY, -2.0f}) *
    glm::rotate(glm::mat4{1.0f}, glm::radians(90.0f),
                glm::vec3{0.0f, 1.0f, 0.0f}) *
    glm::scale(glm::mat4{1.0f}, glm::vec3{0.05f})};
const glm::mat4 vampireMatrix{
    glm::translate(glm::mat4(1.0f), glm::vec3{-2.0f, groundY, -2.0f}) *
    glm::scale(glm::mat4(1.0f), glm::vec3{0.8})};
} // namespace

class DeferredScene : public Scene {
public:
  DeferredScene(Assets &a, int w, int h);

  void update(const FrameContext &f) override;
  void render(const FrameContext &f) override;
  void drawUI() override;

private:
  PhysicsEngine m_physics;

  // Materials
  Material m_teapotMat;
  Material m_groundMat;
  Material m_dragonMat;

  // Animations
  bool m_paused{false};
  float m_animSpeed{1.0f};
  Animator m_vampireAnimator;

  std::vector<Drawable> m_opaque;
  std::vector<Drawable> m_transparent;

  DeferredRenderer m_renderer;
};
