#pragma once

#include "assets.hpp"
#include "deferred_renderer.hpp"
#include "frame_context.hpp"
#include "material.hpp"
#include "scene.hpp"
#include "scene_lights.hpp"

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
const glm::mat4 bulbMatrix{
    glm::translate(glm::mat4{1.0f}, SceneLights::pLight.pos) *
    glm::rotate(glm::mat4{1.0f}, glm::radians(180.0f),
                glm::vec3{0.0f, 0.0f, 1.0f}) *
    glm::scale(glm::mat4{1.0f}, glm::vec3{0.07f})};
} // namespace

class DeferredScene : public Scene {
public:
  DeferredScene(Assets &a, int w, int h);

  void render(const FrameContext &f) override;

private:
  void drawBulb(const FrameContext &);

  Material m_teapotMat;
  Material m_groundMat;
  Material m_dragonMat;

  std::vector<Drawable> m_opaque;
  std::vector<Drawable> m_transparent;
  std::vector<Emissive> m_emissive;

  DeferredRenderer m_renderer;
};