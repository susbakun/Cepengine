#pragma once

#include "assets.hpp"
#include "audio_engine.hpp"
#include "camera.hpp"
#include "scene.hpp"
#include "window.hpp"
#include <memory>

namespace {
constexpr int keys[]{GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3,     GLFW_KEY_4,
                     GLFW_KEY_5, GLFW_KEY_6, GLFW_KEY_7,     GLFW_KEY_8,
                     GLFW_KEY_9, GLFW_KEY_0, GLFW_KEY_MINUS, GLFW_KEY_EQUAL};
} // namespace

class Engine {
public:
  Engine();
  void run();

private:
  static constexpr int kSceneCount{13};

  void switchScene(int index);
  Window m_window;
  Camera m_cam;
  AudioEngine m_audioEngine;
  std::unique_ptr<Assets> m_assets;
  std::unique_ptr<Scene> m_scene;
  int m_sceneIndex{-1};
};