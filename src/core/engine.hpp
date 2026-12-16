#pragma once

#include "assets.hpp"
#include "audio_engine.hpp"
#include "camera.hpp"
#include "imgui_layer.hpp"
#include "scene.hpp"
#include "window.hpp"

#include <array>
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
  static constexpr std::array<const char *, kSceneCount> kSceneNames{
      "Deferred", "Fire",        "Fountain",   "Smoke",        "Teapots",
      "Wave",     "Wireframe",   "Silhouette", "Point Sprite", "BezierCurve",
      "QuadTess", "SurfaceTess", "DepthTess",
  };

  void setUiMode(bool on);
  void switchScene(int index);
  void drawEngineUI();

  Window m_window;
  Camera m_cam;
  AudioEngine m_audioEngine;
  std::unique_ptr<ImGuiLayer> m_ui;
  std::unique_ptr<Assets> m_assets;
  std::unique_ptr<Scene> m_scene;
  int m_sceneIndex{-1};
  bool m_uiMode{false};
  bool m_tabWasDown{false};
};