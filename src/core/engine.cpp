#include "engine.hpp"
#include "deferred_scene.hpp"
#include "frame_context.hpp"
#include "geometry_scene.hpp"
#include "particles_scene.hpp"
#include "scene_lights.hpp"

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
            1.0f},
      m_characterController{m_cam, m_physics},
      m_sound{std::make_unique<Sound>(
          m_audioEngine, "assets/audio/flashlight_click.mp3", Sound::None)} {
  m_window.initilize();
  m_ui = std::make_unique<ImGuiLayer>(&m_window.getWindow());
  m_assets = std::make_unique<Assets>();
  switchScene(0);
}

void Engine::run() {
  double last{glfwGetTime()};
  while (!m_window.getShouldClose()) {
    glfwPollEvents();
    m_ui->beginFrame();

    const double now{glfwGetTime()};
    const float dt{std::min(static_cast<float>(now - last), 0.05f)};
    last = now;

    const bool tab{m_window.getKeys()[GLFW_KEY_TAB]};
    if (tab && !m_tabWasDown)
      setUiMode(!m_uiMode);
    m_tabWasDown = tab;

    if (!m_uiMode) {
      processInput(dt);
    }

    const FrameContext frame{
        .cc = {.proj = m_cam.calculateProjectionMatrix(
                   m_window.getBufferWidth(), m_window.getBufferHeight()),
               .view = m_cam.calculateViewMatrix(),
               .pos = m_cam.getCameraPosition(),
               .front = m_cam.getCameraDirection(),
               .up = m_cam.getCameraUp()},
        .dt = dt,
        .time = static_cast<float>(now),
        .width = m_window.getBufferWidth(),
        .height = m_window.getBufferHeight(),
        .uiMode = m_uiMode,
    };

    m_audioEngine.setListener(m_cam.getCameraPosition(),
                              m_cam.getCameraDirection(), m_cam.getCameraUp());

    drawEngineUI();

    m_physics.update(dt);

    m_scene->update(frame);
    m_scene->render(frame);

    m_ui->endFrame();
    m_window.swapBuffers();
  }
}

void Engine::processInput(GLfloat dt) {
  glm::vec3 movement{m_cam.calculateMovement(m_window.getKeys(), dt)};

  m_characterController.move(movement);

  m_cam.mouseControl(m_window.getXChange(), m_window.getYChange());
  m_cam.scrollControl(m_window.getYScroll());

  if (isKeyPressed(GLFW_KEY_F)) {
    SceneLights::spLight.isEnabled = !SceneLights::spLight.isEnabled;
    m_sound->restart();
  }
}

bool Engine::isKeyPressed(int key) {
  auto &keys{m_window.getKeys()};
  if (keys[key]) {
    keys[key] = false;
    return true;
  }
  return false;
}

void Engine::setUiMode(bool on) {
  m_uiMode = on;
  glfwSetInputMode(&m_window.getWindow(), GLFW_CURSOR,
                   on ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
  // throw away mouse movement accumulated while in UI mode
  if (!on) {
    m_window.getXChange();
    m_window.getYChange();
    m_window.getYScroll();
  }
}

void Engine::switchScene(int index) {
  assert(index >= 0 && index <= kSceneCount);

  m_sceneIndex = index;
  const int w{m_window.getBufferWidth()};
  const int h{m_window.getBufferHeight()};

  // Reset the current scene before moving to the next one
  if (m_scene)
    m_scene->reset();

  if (index == 0) {
    m_scene = std::make_unique<DeferredScene>(*m_assets, m_physics,
                                              m_audioEngine, w, h);
  } else if (index > 0 && index <= 5) {
    m_scene = std::make_unique<ParticlesScene>(
        *m_assets, m_audioEngine, static_cast<ParticleEffect>(index - 1));
  } else if (index > 5 && index <= 12) {
    m_scene = std::make_unique<GeometryScene>(
        *m_assets, w, h, static_cast<GeometryEffect>(index - 6));
  }
}

void Engine::drawEngineUI() {
  ImGui::SetNextWindowPos(ImVec2(20, 100), ImGuiCond_FirstUseEver);

  ImGui::Begin("Engine");
  ImGui::Text("%.1f FPS", ImGui::GetIO().Framerate);

  if (ImGui::BeginTabBar("EngineTabs")) {
    if (ImGui::BeginTabItem("Scenes")) {
      for (int i{}; i < kSceneCount; i++) {
        if (ImGui::RadioButton(kSceneNames[i], m_sceneIndex == i))
          switchScene(i);
      }
      ImGui::EndTabItem();
    }

    if (ImGui::BeginTabItem("Controls")) {
      m_scene->drawUI();
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }

  ImGui::TextDisabled("Tab: switch camera / UI");
  ImGui::End();
}
