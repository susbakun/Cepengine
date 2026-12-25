#pragma once

#include "assets.hpp"
#include "audio_engine.hpp"
#include "camera.hpp"
#include "character_controller.hpp"
#include "imgui_layer.hpp"
#include "physics_engine.hpp"
#include "scene.hpp"
#include "sound.hpp"
#include "window.hpp"

#include <array>
#include <memory>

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

  void processInput(GLfloat dt);
  bool isKeyPressed(int key);

  void setUiMode(bool on);
  void switchScene(int index);
  void drawEngineUI();

  Window m_window;
  Camera m_cam;
  CharacterController m_characterController;
  AudioEngine m_audioEngine;
  PhysicsEngine m_physics;
  std::unique_ptr<ImGuiLayer> m_ui;
  std::unique_ptr<Assets> m_assets{};
  std::unique_ptr<Scene> m_scene;
  std::unique_ptr<Sound> m_sound;
  int m_sceneIndex{-1};
  bool m_uiMode{false};
  bool m_tabWasDown{false};
};
