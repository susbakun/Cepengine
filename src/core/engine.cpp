#include "engine.hpp"
#include "deferred_scene.hpp"
#include "frame_context.hpp"
#include "geometry_scene.hpp"
#include "particles_scene.hpp"

#include <GLFW/glfw3.h>
#include <cassert>
#include <memory>

Engine::Engine()
    : m_cam{glm::vec3{0.0f, 2.0f, 2.0f},
            glm::vec3{0.0f, 1.0f, 0.0f},
            -90.0f,
            0.0f,
            45.0f,
            3.5f,
            1.0f} {
  m_window.initilize();
  m_assets = std::make_unique<Assets>();
  switchScene(0);
}

void Engine::run() {
  double last{glfwGetTime()};
  while (!m_window.getShouldClose()) {
    glfwPollEvents();
    const double now{glfwGetTime()};
    const float dt{std::min(static_cast<float>(now - last), 0.05f)};
    last = now;

    m_cam.keyControl(m_window.getKeys(), dt);
    m_cam.mouseControl(m_window.getXChange(), m_window.getYChange());
    m_cam.scrollControl(m_window.getYScroll());

    for (int i{}; i < kSceneCount; i++)
      if (m_window.getKeys()[keys[i]] && i != m_sceneIndex)
        switchScene(i);

    const FrameContext frame{
        m_cam.calculateProjectionMatrix(m_window.getBufferWidth(),
                                        m_window.getBufferHeight()),
        m_cam.calculateViewMatrix(),
        dt,
        static_cast<float>(now),
        m_window.getBufferWidth(),
        m_window.getBufferHeight()};

    m_audioEngine.setListener(m_cam.getCameraPosition(),
                              m_cam.getCameraDirection(), m_cam.getCameraUp());

    m_scene->update(frame);
    m_scene->render(frame);
    m_window.swapBuffers();
  }
}

void Engine::switchScene(int index) {
  assert(index >= 0 && index <= 11);

  m_sceneIndex = index;
  const int w{m_window.getBufferWidth()};
  const int h{m_window.getBufferHeight()};

  // Reset the current scene before moving to the next one
  if (m_scene)
    m_scene->reset();

  if (index == 0) {
    m_scene = std::make_unique<DeferredScene>(*m_assets, w, h);
  } else if (index > 0 && index <= 5) {
    m_scene = std::make_unique<ParticlesScene>(
        *m_assets, m_audioEngine, static_cast<ParticleEffect>(index - 1));
  } else if (index > 5 && index <= 12) {
    m_scene = std::make_unique<GeometryScene>(
        *m_assets, w, h, static_cast<GeometryEffect>(index - 5));
  }
}