#pragma once

#include <glad/gl.h>

#include <GLFW/glfw3.h>
#include <array>
#include <memory>

struct GlfwWindowDeleter {
  void operator()(GLFWwindow *w) const { glfwDestroyWindow(w); }
};

class Window {
public:
  Window() = default;
  Window(GLint width, GLint height);

  GLint initilize();

  GLFWwindow &getWindow() const;

  GLint getBufferWidth() const;
  GLint getBufferHeight() const;

  bool getShouldClose() const;

  std::array<bool, 1024> &getKeys();

  GLfloat getXChange();
  GLfloat getYChange();
  GLfloat getYScroll();

  void swapBuffers() const;

  ~Window();

private:
  std::unique_ptr<GLFWwindow, GlfwWindowDeleter> m_window{nullptr};

  GLint m_width{};
  GLint m_height{};
  GLint m_bufferWidth{};
  GLint m_bufferHeight{};

  std::array<bool, 1024> m_keys{};

  GLfloat m_lastX{};
  GLfloat m_lastY{};
  GLfloat m_yScroll{};
  GLfloat m_xChange{};
  GLfloat m_yChange{};

  bool m_mouseFirstMoved{true};

  void setCallbacks() const;

  static void handleKeys(GLFWwindow *window, GLint key, GLint code,
                         GLint action, GLint mode);
  static void handleMouse(GLFWwindow *window, GLdouble xPos, GLdouble yPos);
  static void handleScroll(GLFWwindow *window, GLdouble xOffset,
                           GLdouble yOffset);
  static void handleFramebufferSize(GLFWwindow *window, GLint width,
                                    GLint height);
};
