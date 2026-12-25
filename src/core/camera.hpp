#pragma once

#include <array>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <GLFW/glfw3.h>

class Camera {
public:
  Camera(const glm::vec3 &startPosition, const glm::vec3 &up, GLfloat startYaw,
         GLfloat startPitch, GLfloat cameraFOV, GLfloat startMoveSpeed,
         GLfloat startTurnSpeed);

  glm::vec3 calculateMovement(const std::array<bool, 1024> &keys,
                              GLfloat deltaTime);
  void mouseControl(GLfloat xChange, GLfloat yChange);
  void scrollControl(GLfloat yScroll);

  glm::vec3 getCameraPosition() const;
  glm::vec3 getCameraDirection() const;
  glm::vec3 getCameraUp() const;
  GLfloat getCameraFOV() const;

  void setPosition(const glm::vec3 &pos);

  glm::mat4 calculateViewMatrix() const;
  glm::mat4 calculateProjectionMatrix(int w, int h) const;

private:
  glm::vec3 m_position;
  glm::vec3 m_front;
  glm::vec3 m_up{};
  glm::vec3 m_right{};
  glm::vec3 m_worldUp;

  GLfloat m_yaw;
  GLfloat m_pitch;

  GLfloat m_fov;

  GLfloat m_moveSpeed;
  GLfloat m_turnSpeed;

  void update();
};
