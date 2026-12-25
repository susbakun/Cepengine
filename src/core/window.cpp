#include <iostream>

#include "camera.hpp"
#include "check.hpp"
#include "window.hpp"

Window::Window(GLint width, GLint height) : m_width{width}, m_height{height} {}

GLint Window::initilize() {
  if (!glfwInit()) {
    std::cerr << "Unable to initialize GLFW!\n";
    return EXIT_FAILURE;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
  glfwWindowHint(GL_SAMPLES, 8);

  GLFWmonitor *monitor = glfwGetPrimaryMonitor();
  const GLFWvidmode *mode = glfwGetVideoMode(monitor);

  // Create with width and height if they're provided
  if (m_width && m_height) {
    m_window.reset(
        glfwCreateWindow(m_width, m_height, "shd4", monitor, nullptr));
  } else {
    m_window.reset(
        glfwCreateWindow(mode->width, mode->height, "shd4", monitor, nullptr));
  }

  if (!m_window) {
    std::cerr << "Unable to create window!\n";
    glfwTerminate();
    return EXIT_FAILURE;
  }

  glfwMakeContextCurrent(m_window.get());

  glfwGetFramebufferSize(m_window.get(), &m_bufferWidth, &m_bufferHeight);

  if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
    std::cerr << "Unable to load OpenGL functions!\n";
    glfwDestroyWindow(m_window.get());
    glfwTerminate();
    return EXIT_FAILURE;
  }
  checkGL("after gladLoadGL");

  glfwSetInputMode(m_window.get(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  setCallbacks();

  glEnable(GL_CULL_FACE);
  glEnable(GL_MULTISAMPLE);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);

  glViewport(0, 0, m_bufferWidth, m_bufferHeight);

  glfwSetWindowUserPointer(m_window.get(), this);

  return 0;
}

GLFWwindow &Window::getWindow() const { return *m_window; }

GLint Window::getBufferWidth() const { return m_bufferWidth; }

GLint Window::getBufferHeight() const { return m_bufferHeight; }

bool Window::getShouldClose() const {
  return glfwWindowShouldClose(m_window.get());
}

std::array<bool, 1024> &Window::getKeys() { return m_keys; }

void Window::swapBuffers() const { glfwSwapBuffers(m_window.get()); }

GLfloat Window::getXChange() {
  const GLfloat theChange{m_xChange};
  m_xChange = 0.0f;
  return theChange;
}

GLfloat Window::getYChange() {
  const GLfloat theChange{m_yChange};
  m_yChange = 0.0f;
  return theChange;
}

GLfloat Window::getYScroll() {
  const GLfloat theChange{m_yScroll};
  m_yScroll = 0.0f;
  return theChange;
}

void Window::setCallbacks() const {
  glfwSetKeyCallback(m_window.get(), handleKeys);
  glfwSetCursorPosCallback(m_window.get(), handleMouse);
  glfwSetScrollCallback(m_window.get(), handleScroll);
  glfwSetFramebufferSizeCallback(m_window.get(), handleFramebufferSize);
}

void Window::handleKeys(GLFWwindow *window, GLint key, GLint code, GLint action,
                        GLint mode) {
  auto theWindow{static_cast<Window *>(glfwGetWindowUserPointer(window))};

  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
    glfwSetWindowShouldClose(window, true);
  }

  if (key >= 0 && key < 1024) {
    if (action == GLFW_PRESS) {
      theWindow->m_keys[key] = true;
    } else if (action == GLFW_RELEASE) {
      if (key != 70)
        theWindow->m_keys[key] = false;
    }
  }
}

void Window::handleMouse(GLFWwindow *window, GLdouble xPos, GLdouble yPos) {
  auto theWindow{static_cast<Window *>(glfwGetWindowUserPointer(window))};

  if (theWindow->m_mouseFirstMoved) {
    theWindow->m_lastX = static_cast<GLfloat>(xPos);
    theWindow->m_lastY = static_cast<GLfloat>(yPos);
    theWindow->m_mouseFirstMoved = false;
  }

  theWindow->m_xChange = static_cast<GLfloat>(xPos) - theWindow->m_lastX;
  theWindow->m_yChange = theWindow->m_lastY - static_cast<GLfloat>(yPos);

  theWindow->m_lastX = static_cast<GLfloat>(xPos);
  theWindow->m_lastY = static_cast<GLfloat>(yPos);
}

void Window::handleScroll(GLFWwindow *window, GLdouble xOffset,
                          GLdouble yOffset) {
  auto theWindow{static_cast<Window *>(glfwGetWindowUserPointer(window))};

  theWindow->m_yScroll = static_cast<GLfloat>(yOffset);
}

void Window::handleFramebufferSize(GLFWwindow *window, GLint width,
                                   GLint height) {
  glViewport(0, 0, width, height);
}

Window::~Window() { glfwTerminate(); }
