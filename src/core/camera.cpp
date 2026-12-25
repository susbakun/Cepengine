#include "camera.hpp"

Camera::Camera(const glm::vec3 &startPosition, const glm::vec3 &up,
               GLfloat startYaw, GLfloat startPitch, GLfloat cameraFOV,
               GLfloat startMoveSpeed, GLfloat startTurnSpeed)
    : m_position{startPosition}, m_worldUp{up}, m_yaw{startYaw},
      m_pitch{startPitch}, m_fov{cameraFOV},
      m_front{glm::vec3{0.0f, 0.0f, -1.0f}}, m_moveSpeed{startMoveSpeed},
      m_turnSpeed{startTurnSpeed} {
  update();
}

glm::vec3 Camera::calculateMovement(const std::array<bool, 1024> &keys,
                                    GLfloat deltaTime) {
  const GLfloat velocity = deltaTime * m_moveSpeed;
  glm::vec3 moveDirection{0.0f};

  if (keys[GLFW_KEY_W]) {
    moveDirection += m_front;
  }
  if (keys[GLFW_KEY_S]) {
    moveDirection -= m_front;
  }
  if (keys[GLFW_KEY_A]) {
    moveDirection -= m_right;
  }
  if (keys[GLFW_KEY_D]) {
    moveDirection += m_right;
  }
  if (keys[GLFW_KEY_Q]) {
    moveDirection -= m_worldUp;
  }
  if (keys[GLFW_KEY_E]) {
    moveDirection += m_worldUp;
  }

  moveDirection = glm::normalize(moveDirection);
  return velocity * moveDirection;
}

void Camera::mouseControl(GLfloat xChange, GLfloat yChange) {
  xChange *= m_turnSpeed;
  yChange *= m_turnSpeed;

  m_yaw += xChange;
  m_pitch += yChange;

  if (m_pitch > 89.0f) {
    m_pitch = 89.0f;
  }

  if (m_pitch < -89.0f) {
    m_pitch = -89.0f;
  }

  update();
}

void Camera::scrollControl(GLfloat yScroll) {
  m_fov -= static_cast<GLfloat>(yScroll);

  if (m_fov < 1.0f) {
    m_fov = 1.0f;
  }
  if (m_fov > 45.0f) {
    m_fov = 45.0f;
  }
}

glm::mat4 Camera::calculateViewMatrix() const {
  return glm::lookAt(m_position, m_position + m_front, m_worldUp);
}
glm::mat4 Camera::calculateProjectionMatrix(int w, int h) const {
  return glm::perspective(glm::radians(getCameraFOV()),
                          static_cast<float>(w) / h, 0.1f, 100.0f);
}

glm::vec3 Camera::getCameraPosition() const { return m_position; };

glm::vec3 Camera::getCameraDirection() const { return glm::normalize(m_front); }

glm::vec3 Camera::getCameraUp() const { return glm::normalize(m_up); }

GLfloat Camera::getCameraFOV() const { return m_fov; }

void Camera::setPosition(const glm::vec3 &pos) { m_position = pos; }

void Camera::update() {
  m_front.x = glm::cos(glm::radians(m_pitch)) * glm::cos(glm::radians(m_yaw));
  m_front.y = glm::sin(glm::radians(m_pitch));
  m_front.z = glm::cos(glm::radians(m_pitch)) * glm::sin(glm::radians(m_yaw));
  m_front = glm::normalize(m_front);

  m_right = glm::normalize(glm::cross(m_front, m_worldUp));
  m_up = glm::normalize(glm::cross(m_right, m_front));
}
