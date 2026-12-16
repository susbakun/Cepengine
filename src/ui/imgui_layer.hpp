#pragma once

#include <glad/gl.h>
#include <imgui.h>

struct GLFWwindow;

class ImGuiLayer {
public:
  explicit ImGuiLayer(GLFWwindow *window);
  ~ImGuiLayer();
  ImGuiLayer(const ImGuiLayer &) = delete;
  ImGuiLayer &operator=(const ImGuiLayer &) = delete;

  void beginFrame();
  void endFrame();
  bool wantsTextInput() const;
};