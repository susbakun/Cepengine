#include "deferred_scene.hpp"
#include "aabb.hpp"
#include "audio_engine.hpp"
#include "bounding_sphere.hpp"
#include "capsule.hpp"
#include "frame_context.hpp"
#include "physics_engine.hpp"
#include "physics_object.hpp"
#include "raycast.hpp"

#include <imgui.h>

#include <ImGuizmo.h>
#include <cstddef>
#include <memory>

class GLSLProgram;
class Camera;

DeferredScene::DeferredScene(Assets &a, PhysicsEngine &physics,
                             AudioEngine &audioEngine, int w, int h)
    : m_renderer{w, h, a}, m_budaAnimator{&a.walkAnimation},
      m_physics{physics} {
  m_teapotMat.set("Material.K", glm::vec3{0.793f, 0.218f, 0.071f});
  m_teapotMat.set("Material.Shininess", 128.0f);
  m_teapotMat.set("Material.Alpha", 1.0f);
  m_teapotMat.set("BaseTex", a.whiteTex);
  m_teapotMat.set("NormalMap", a.gnormalTex);
  m_teapotMat.set("HeightMap", a.whiteTex);
  m_teapotMat.set("SpecularMap", a.whiteTex);

  m_groundMat.set("Material.K", glm::vec3{0.21f});
  m_groundMat.set("Material.Shininess", 50.0f);
  m_groundMat.set("Material.Alpha", 1.0f);
  m_groundMat.set("BaseTex", a.whiteTex);
  m_groundMat.set("NormalMap", a.gnormalTex);
  m_groundMat.set("HeightMap", a.whiteTex);
  m_groundMat.set("SpecularMap", a.whiteTex);

  m_dragonMat.set("Material.K", glm::vec3{0.0f, 0.8f, 0.2f});
  m_dragonMat.set("Material.Shininess", 128.0f);
  m_dragonMat.set("Material.Alpha", 0.4f);
  m_dragonMat.set("BaseTex", a.whiteTex);
  m_dragonMat.set("NormalMap", a.gnormalTex);
  m_dragonMat.set("HeightMap", a.whiteTex);

  m_sphereMat1.set("Material.K", glm::vec3{1.0f, 1.0f, 1.0f});
  m_sphereMat1.set("Material.Shininess", 128.0f);
  m_sphereMat1.set("Material.Alpha", 0.4f);
  m_sphereMat1.set("BaseTex", a.whiteTex);
  m_sphereMat1.set("NormalMap", a.gnormalTex);
  m_sphereMat1.set("HeightMap", a.whiteTex);

  m_sphereMat2.set("Material.K", glm::vec3{1.0f, 0.0f, 1.0f});
  m_sphereMat2.set("Material.Shininess", 128.0f);
  m_sphereMat2.set("Material.Alpha", 0.4f);
  m_sphereMat2.set("BaseTex", a.whiteTex);
  m_sphereMat2.set("NormalMap", a.gnormalTex);
  m_sphereMat2.set("HeightMap", a.whiteTex);

  m_waterMat.set("NormalMap", a.waterNormalTex);
  m_waterMat.set("Material.Shininess", 256.0f);

  m_opaque = {
      {[&a](GLSLProgram &shader) { a.teapot.renderModel(shader); },
       &m_teapotMat, teapotTransform}, // 0
      {[&a](GLSLProgram &shader) { a.payphone.renderModel(shader); }, nullptr,
       payphoneTransform}, // 1
      {[&a](GLSLProgram &shader) { a.buda.renderModel(shader); }, nullptr,
       budaTransform, &m_budaAnimator}, // 2
      {[&a](GLSLProgram &shader) { a.ground.renderMesh(); }, &m_groundMat,
       groundTransform}, // 3
      {[&a](GLSLProgram &shader) { a.sphere1.renderModel(shader); },
       &m_sphereMat1, sphere1Transform}, // 4
      {[&a](GLSLProgram &shader) { a.sphere2.renderModel(shader); },
       &m_sphereMat2, sphere2Transform}, // 5
  };

  m_transparent = {
      {[&a](GLSLProgram &shader) { a.dragon.renderModel(shader); },
       &m_dragonMat, dragonTransform},
  };

  m_water = {
      {[&a](GLSLProgram &shader) { a.water.renderMesh(); }, &m_waterMat,
       waterTransform}, // 6
  };

  // static boxes (inverse mass 0)
  addBody(
      m_opaque[0],
      std::make_unique<AABB>(a.teapot.calculateBoundingAABB(teapotTransform)),
      still, 0.0f);
  addBody(m_opaque[1],
          std::make_unique<AABB>(
              a.payphone.calculateBoundingAABB(payphoneTransform)),
          still, 0.0f);
  addBody(m_opaque[2],
          std::make_unique<Capsule>(budaTransform.getPosition(), 1.8f, 0.35f),
          glm::vec3{0.0f}, 0.0f);
  addBody(
      m_opaque[3],
      std::make_unique<AABB>(a.ground.calculateBoundingAABB(groundTransform)),
      still, 0.0f);
  addBody(
      m_transparent[0],
      std::make_unique<AABB>(a.dragon.calculateBoundingAABB(dragonTransform)),
      still, 0.0f);

  // moving spheres
  addBody(m_opaque[4],
          std::make_unique<BoundingSphere>(
              a.sphere1.calculateBoundingSphere(sphere1Transform)),
          {2.0f, 0.0f, 0.0f}, 1.0f);
  addBody(m_opaque[5],
          std::make_unique<BoundingSphere>(
              a.sphere2.calculateBoundingSphere(sphere2Transform)),
          {-2.0f, 0.0f, 0.0f}, 1.0f);

  // Audio
  m_sound = std::make_unique<Sound>(audioEngine, "assets/audio/rain.mp3",
                                    Sound::Loop | Sound::Spatial);
  m_sound->setRange(1.0f, 20.0f);

  m_budaAnimator.crossFadeTo(&a.punchAnimation);
}

void DeferredScene::update(const FrameContext &f) {
  const float dt{m_paused ? 0.0f : f.dt * m_animSpeed};

  updateAnimators(dt);

  updateColliders(m_opaque);
  updateColliders(m_transparent);
  updateMouseRayCast(f);

  updateLights(f);

  updateSound();
}

void DeferredScene::render(const FrameContext &f) {
  m_renderer.render(f, m_opaque, m_transparent, m_water, m_isRaining);
  if (m_showColliders)
    m_debug.draw(m_physics, f.cc.proj * f.cc.view, m_picked);
}

void DeferredScene::drawUI() {
  ImGui::Checkbox("Paused", &m_paused);
  ImGui::SameLine();
  if (ImGui::Button("Restart")) {
    m_budaAnimator.reset();
  }
  ImGui::SliderFloat("Speed", &m_animSpeed, 0.0f, 3.0f, "%.2fx");
  ImGui::SliderFloat("Blend Factor", &m_blendFactor, 0.0f, 1.0f, "%.2fx");
  float time{m_budaAnimator.getTime()};
  if (ImGui::SliderFloat("Time", &time, 0.0f, m_budaAnimator.getDuration(),
                         "%.1f ticks")) {
    m_budaAnimator.setTime(time);
    m_paused = true;
  }

  ImGui::Separator();

  ImGui::Checkbox("Show colliders", &m_showColliders);

  ImGui::Checkbox("Rain", &m_isRaining);
}

void DeferredScene::reset() {
  if (m_sound)
    m_sound.reset();
}

void DeferredScene::addBody(Drawable &d, std::unique_ptr<Collider> collider,
                            const glm::vec3 &velocity, float inverseMass) {
  d.centerOffset = collider->getCenter() - d.transform.getPosition();
  d.physicsId = m_physics.addObject(std::make_unique<PhysicsObject>(
      std::move(collider), velocity, inverseMass));
}

void DeferredScene::updateAnimators(float dt) {
  m_budaAnimator.updateAnimation(dt, m_blendFactor);
}

void DeferredScene::updateColliders(std::vector<Drawable> &drawables) {
  for (auto &drawable : drawables) {
    if (!drawable.physicsId)
      continue;

    // We handle the objects with an animator separately
    if (drawable.animator) {
      const glm::vec3 hipsModel{
          drawable.animator->getBoneModelPosition("mixamorig_Hips")};
      const glm::vec3 hipsWorld{glm::vec3(drawable.transform.getMatrix() *
                                          glm::vec4{hipsModel, 1.0f})};
      m_physics.getObject(*drawable.physicsId)->setPosition(hipsWorld);
      continue;
    }

    const auto &object{m_physics.getObject(*drawable.physicsId)};

    drawable.transform.setPosition(object->getPosition() -
                                   drawable.centerOffset);
  }
}

void DeferredScene::updateMouseRayCast(const FrameContext &f) {
  const ImGuiIO &io{ImGui::GetIO()};
  if (ImGui::IsMouseClicked(0) && !io.WantCaptureMouse &&
      ImGui::IsMousePosValid()) {
    // mouse -> [-1, 1], with y flipped
    const float x{2.0f * io.MousePos.x / io.DisplaySize.x - 1.0f};
    const float y{1.0f - 2.0f * io.MousePos.y / io.DisplaySize.y};

    const glm::mat4 inv{glm::inverse(f.cc.proj * f.cc.view)};
    glm::vec4 nearP{inv * glm::vec4{x, y, -1.0f, 1.0f}};
    glm::vec4 farP{inv * glm::vec4{x, y, 1.0f, 1.0f}};
    nearP /= nearP.w;
    farP /= farP.w;

    const Ray ray{glm::vec3{nearP}, glm::normalize(glm::vec3{farP - nearP})};
    const auto hit{m_physics.rayCast(ray)};
    m_picked = hit ? std::optional{hit->body} : std::nullopt;
  }

  // Exept buda
  if (f.uiMode && m_picked && m_picked != m_opaque[2].physicsId) {
    ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
    ImGuizmo::SetRect(0.0f, 0.0f, io.DisplaySize.x, io.DisplaySize.y);

    glm::mat4 m{glm::translate(glm::mat4{1.0f},
                               m_physics.getObject(*m_picked)->getPosition())};

    if (ImGuizmo::Manipulate(glm::value_ptr(f.cc.view),
                             glm::value_ptr(f.cc.proj), ImGuizmo::TRANSLATE,
                             ImGuizmo::WORLD, glm::value_ptr(m)))
      m_physics.getObject(*m_picked)->setPosition(glm::vec3{m[3]});
  }
}
void DeferredScene::updateLights(const FrameContext &f) {
  SceneLights::updateSpot(f.cc.view);
}

void DeferredScene::updateSound() {
  if (m_isRaining && !m_sound->isPlaying())
    m_sound->restart();
  else if (!m_isRaining && m_sound->isPlaying())
    m_sound->stop();
}
