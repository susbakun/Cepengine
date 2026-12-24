#include "deferred_scene.hpp"

#include <imgui.h>

class GLSLProgram;
class Camera;

DeferredScene::DeferredScene(Assets &a, int w, int h)
    : m_renderer{w, h, a}, m_vampireAnimator{&a.danceAnimation} {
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

  PhysicsObject teapotPhysics{
      glm::vec3(teapotMatrix[3]),
      glm::vec3{0.0f, 1.0f, 0.0f},
  };

  std::size_t teapotPhysicsId{m_physics.addObject(teapotPhysics)};

  m_opaque = {
      {[&a](GLSLProgram &shader) { a.teapot.renderModel(shader); },
       &m_teapotMat, teapotMatrix, nullptr, teapotPhysicsId},
      {[&a](GLSLProgram &shader) { a.payphone.renderModel(shader); }, nullptr,
       payphoneMatrix},
      {[&a](GLSLProgram &shader) { a.vampire.renderModel(shader); }, nullptr,
       vampireMatrix, &m_vampireAnimator},
      {[&a](GLSLProgram &shader) { a.ground.renderMesh(); }, &m_groundMat,
       groundMatrix},
  };

  m_transparent = {{[&a](GLSLProgram &shader) { a.dragon.renderModel(shader); },
                    &m_dragonMat, dragonMatrix}};
}

void DeferredScene::update(const FrameContext &f) {
  const float dt{m_paused ? 0.0f : f.dt * m_animSpeed};
  m_vampireAnimator.updateAnimation(dt);

  m_physics.simulate(dt);

  for (auto &drawable : m_opaque) {
    if (!drawable.physicsId)
      continue;

    const auto &object{m_physics.getObject(*drawable.physicsId)};

    drawable.transform = glm::translate(glm::mat4{1.0f}, object.getPosition());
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
