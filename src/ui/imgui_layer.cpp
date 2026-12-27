#include "imgui_layer.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <glad/gl.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <ImGuizmo.h>

ImGuiLayer::ImGuiLayer(GLFWwindow *window) {
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::GetIO().IniFilename = nullptr;
  ImGui::StyleColorsDark();

  int w{}, h{};
  glfwGetWindowSize(window, &w, &h);
  const float scale{std::max(1.0f, h / 720.0f)}; // tune 720 to taste
  ImGui::GetStyle().ScaleAllSizes(scale);        // padding, buttons, etc.
  ImGui::GetIO().FontGlobalScale = scale;        // text

  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 410");
}

void ImGuiLayer::beginFrame() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
  ImGuizmo::BeginFrame();
}

void ImGuiLayer::endFrame() {
  ImGui::Render();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool ImGuiLayer::wantsTextInput() const { return ImGui::GetIO().WantTextInput; }

ImGuiLayer::~ImGuiLayer() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}
