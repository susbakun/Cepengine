#include "deferred_scene.hpp"
#include "aabb.hpp"
#include "bounding_sphere.hpp"
#include "physics_engine.hpp"
#include "physics_object.hpp"

#include <imgui.h>
#include <memory>

class GLSLProgram;
class Camera;

DeferredScene::DeferredScene(Assets &a, PhysicsEngine &physics, int w, int h)
    : m_renderer{w, h, a}, m_vampireAnimator{&a.danceAnimation},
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

  auto teapotBoundingSphere{
      std::make_unique<AABB>(a.teapot.calculateBoundingAABB(teapotTransform))};
  auto teapotPhysics{std::make_unique<PhysicsObject>(
      std::move(teapotBoundingSphere), glm::vec3{0.0f, 0.0f, 0.0f}, 0.0f)};
  std::size_t teapotPhysicsId{m_physics.addObject(std::move(teapotPhysics))};

  auto sp1BoundingSphere{std::make_unique<BoundingSphere>(
      a.sphere1.calculateBoundingSphere(sphere1Transform))};
  auto sphere1Physics{std::make_unique<PhysicsObject>(
      std::move(sp1BoundingSphere), glm::vec3{0.0f, -1.0f, 0.0f}, 1.0f)};
  std::size_t sphere1PhysicsId{m_physics.addObject(std::move(sphere1Physics))};

  auto sp2BounbdingSphere{std::make_unique<BoundingSphere>(
      a.sphere2.calculateBoundingSphere(sphere2Transform))};
  auto sphere2Physics{std::make_unique<PhysicsObject>(
      std::move(sp2BounbdingSphere), glm::vec3{-2.0f, 0.0f, 0.0f}, 1.0f)};
  std::size_t sphere2PhysicsId{m_physics.addObject(std::move(sphere2Physics))};

  m_opaque = {
      {[&a](GLSLProgram &shader) { a.teapot.renderModel(shader); },
       &m_teapotMat, teapotTransform, nullptr, teapotPhysicsId,
       a.teapot.getLocalCenter()},
      {[&a](GLSLProgram &shader) { a.payphone.renderModel(shader); }, nullptr,
       payphoneTransform},
      {[&a](GLSLProgram &shader) { a.vampire.renderModel(shader); }, nullptr,
       vampireTransform, &m_vampireAnimator},
      {[&a](GLSLProgram &shader) { a.ground.renderMesh(); }, &m_groundMat,
       groundTransform},
      {[&a](GLSLProgram &shader) { a.sphere1.renderModel(shader); },
       &m_sphereMat1, sphere1Transform, nullptr, sphere1PhysicsId,
       a.sphere1.getLocalCenter()},
      {[&a](GLSLProgram &shader) { a.sphere2.renderModel(shader); },
       &m_sphereMat2, sphere2Transform, nullptr, sphere2PhysicsId,
       a.sphere2.getLocalCenter()},
  };

  m_transparent = {{[&a](GLSLProgram &shader) { a.dragon.renderModel(shader); },
                    &m_dragonMat, dragonTransform}};
}

void DeferredScene::update(const FrameContext &f) {
  const float dt{m_paused ? 0.0f : f.dt * m_animSpeed};
  m_vampireAnimator.updateAnimation(dt);

  for (auto &drawable : m_opaque) {
    if (!drawable.physicsId)
      continue;

    const auto &object{m_physics.getObject(*drawable.physicsId)};

    glm::vec3 offset{drawable.centerOffset * drawable.transform.getScale()};

    drawable.transform.setPosition(object->getPosition() - offset);
  }

  for (auto &drawable : m_transparent) {
    if (!drawable.physicsId)
      continue;

    const auto &object{m_physics.getObject(*drawable.physicsId)};

    glm::vec3 offset{drawable.centerOffset * drawable.transform.getScale()};

    drawable.transform.setPosition(object->getPosition() - offset);
  }
}

void DeferredScene::render(const FrameContext &f) {
  m_renderer.render(f, m_opaque, m_transparent);
}

void DeferredScene::drawUI() {
  ImGui::Checkbox("Paused", &m_paused);
  ImGui::SameLine();
  if (ImGui::Button("Restart")) {
    m_vampireAnimator.reset();
  }

  ImGui::SliderFloat("Speed", &m_animSpeed, 0.0f, 3.0f, "%.2fx");

  float time{m_vampireAnimator.getTime()};
  if (ImGui::SliderFloat("Time", &time, 0.0f, m_vampireAnimator.getDuration(),
                         "%.1f ticks")) {
    m_vampireAnimator.setTime(time);
    m_paused = true;
  }
}
