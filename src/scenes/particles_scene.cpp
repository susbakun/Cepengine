#include "particles_scene.hpp"
#include "check.hpp"

#include <GLFW/glfw3.h>
#include <glad/gl.h>

ParticlesScene::ParticlesScene(Assets &a, AudioEngine &audioEngine,
                               ParticleEffect effect)
    : m_a{a}, m_effect{effect} {

  // Uniforms
  m_fireUpdate.use();
  m_fireUpdate.setUniform("ParticleLifetime", 3.0f);
  m_fireUpdate.setUniform("Accel", glm::vec3{0.0f, 0.1f, 0.0f});
  m_fireUpdate.setUniform("SpawnRadius", 1.5f);
  m_fireRender.use();
  m_fireRender.setUniform("ParticleLifetime", 3.0f);
  m_fireRender.setUniform("ParticleSize", 0.5f);

  m_fountainUpdate.use();
  m_fountainUpdate.setUniform("ParticleLifetime", 3.0f);
  m_fountainUpdate.setUniform("Accel", glm::vec3{0.0f, -0.5f, 0.0f});
  m_fountainUpdate.setUniform("SpawnRadius", 0.0f);
  m_fountainRender.use();
  m_fountainRender.setUniform("ParticleLifetime", 3.0f);
  m_fountainRender.setUniform("ParticleSize", 0.05f);

  m_smokeUpdate.use();
  m_smokeUpdate.setUniform("ParticleLifetime", 5.0f);
  m_smokeUpdate.setUniform("Accel", glm::vec3{0.0f, 0.1f, 0.0f});
  m_smokeUpdate.setUniform("SpawnRadius", 1.5f);
  m_smokeRender.use();
  m_smokeRender.setUniform("ParticleLifetime", 5.0f);

  m_teapotInstanceUpdate.use();
  m_teapotInstanceUpdate.setUniform("ParticleLifetime", 10.5f);
  m_teapotInstanceUpdate.setUniform("Accel", glm::vec3{0.0f, 0.1f, 0.0f});
  m_teapotInstanceUpdate.setUniform("SpawnRadius", 20.0f);
  m_teapotInstanceRender.use();
  m_teapotInstanceRender.setUniform("ParticleLifetime", 10.5f);
  m_teapotInstanceRender.setLightConstants();

  m_waveProgram.use();
  m_waveProgram.setLightConstants();

  // Materials set
  m_fireMat.set("BaseTex", a.fireTex);

  m_fountainMat.set("BaseTex", a.fountainTex);

  m_smokeMat.set("BaseTex", a.smokeTex);

  m_teapotInstanceMat.set("Material.K", glm::vec3{0.793f, 0.218f, 0.071f});
  m_teapotInstanceMat.set("Material.Shininess", 128.0f);
  m_teapotInstanceMat.set("Material.Alpha", 1.0f);
  m_teapotInstanceMat.set("BaseTex", m_a.whiteTex);
  m_teapotInstanceMat.set("NormalMap", m_a.gnormalTex);
  m_teapotInstanceMat.set("HeightMap", m_a.whiteTex);

  m_waveMat.set("Material.K", glm::vec3{0.793f, 0.218f, 0.071f});
  m_waveMat.set("Material.Shininess", 128.0f);
  m_waveMat.set("Material.Alpha", 1.0f);
  m_waveMat.set("BaseTex", m_a.whiteTex);
  m_waveMat.set("NormalMap", m_a.gnormalTex);
  m_waveMat.set("HeightMap", m_a.whiteTex);

  // Audio
  if (effect == ParticleEffect::Fire) {
    m_sound =
        std::make_unique<Sound>(audioEngine, "assets/audio/fire_crackle.mp3",
                                Sound::Loop | Sound::Spatial);
    m_sound->setPosition(emitterPos);
    m_sound->setRange(1.0f, 20.0f);
    m_sound->play();
  }
}

void ParticlesScene::update(const FrameContext &f) {
  switch (m_effect) {
  case ParticleEffect::Fire:
    m_fireUpdate.use();
    m_fireUpdate.setUniform("DeltaT", f.dt);
    m_fire.update();
    break;

  case ParticleEffect::Fountain:
    m_fountainUpdate.use();
    m_fountainUpdate.setUniform("DeltaT", f.dt);
    m_fountain.update();
    break;

  case ParticleEffect::Smoke:
    m_smokeUpdate.use();
    m_smokeUpdate.setUniform("DeltaT", f.dt);
    m_smoke.update();
    break;

  case ParticleEffect::Teapot:
    m_teapotInstanceUpdate.use();
    m_teapotInstanceUpdate.setUniform("DeltaT", f.dt);
    m_teapotInstance.update();
    break;

  case ParticleEffect::Wave:
    m_waveProgram.use();
    m_waveProgram.setUniform("Time", static_cast<float>(glfwGetTime()));
    break;
  }
}

void ParticlesScene::render(const FrameContext &f) {
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);

  switch (m_effect) {
  case ParticleEffect::Fire:
    m_fireRender.use();
    m_fireRender.setCameraUniforms(f.cc.proj, f.cc.view);
    m_fireRender.setObjectUniforms(f.cc.proj, f.cc.view,
                                   emitterTransform.getMatrix());
    m_fireMat.bind(m_fireRender);
    m_fire.render(m_a.particleQuad, m_fireRender);
    checkGL("After fire render");
    break;

  case ParticleEffect::Fountain:
    m_fountainRender.use();
    m_fountainRender.setCameraUniforms(f.cc.proj, f.cc.view);
    m_fountainRender.setObjectUniforms(f.cc.proj, f.cc.view,
                                       emitterTransform.getMatrix());
    m_fountainMat.bind(m_fountainRender);
    m_fountain.render(m_a.particleQuad, m_fountainRender);
    checkGL("After fountain render");
    break;

  case ParticleEffect::Smoke:
    m_smokeRender.use();
    m_smokeRender.setCameraUniforms(f.cc.proj, f.cc.view);
    m_smokeRender.setObjectUniforms(f.cc.proj, f.cc.view,
                                    emitterTransform.getMatrix());
    m_smokeMat.bind(m_smokeRender);
    m_smoke.render(m_a.particleQuad, m_smokeRender);
    checkGL("After smoke render");
    break;

  case ParticleEffect::Teapot:
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    m_teapotInstanceRender.use();
    m_teapotInstanceRender.setCameraUniforms(f.cc.proj, f.cc.view);
    m_teapotInstanceRender.setObjectUniforms(f.cc.proj, f.cc.view,
                                             emitterTransform.getMatrix());
    m_teapotInstanceRender.setLightUniforms(f.cc.view);
    m_teapotInstanceMat.bind(m_teapotInstanceRender);
    m_teapotInstance.render(m_a.teapot, m_teapotInstanceRender);
    checkGL("After teapot render");
    break;

  case ParticleEffect::Wave:
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    m_waveProgram.use();
    m_waveProgram.setCameraUniforms(f.cc.proj, f.cc.view);
    m_waveProgram.setLightUniforms(f.cc.view);
    m_waveProgram.setObjectUniforms(f.cc.proj, f.cc.view,
                                    emitterTransform.getMatrix());
    m_waveMat.bind(m_waveProgram);
    m_a.plane.renderMesh();
    checkGL("After wave render");
  }

  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
}

void ParticlesScene::reset() {
  if (m_sound)
    m_sound->stop();
}
