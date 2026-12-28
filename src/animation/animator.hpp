#pragma once

#include "animation.hpp"

#include <vector>

class GLSLProgram;

class Animator {
public:
  Animator(Animation *animation);

  void crossFadeTo(Animation *next, float seconds = 0.3f);

  void updateAnimation(float dt, float blendFactor = 0.0f);

  float getTime() const;
  void setTime(float t);
  void reset();
  float getDuration() const;

  void playAnimation(Animation *pAnimation);

  void use(GLSLProgram &program);

  void calculateBoneTransform(const AssimpNodeData *node,
                              glm::mat4 parentTransform,
                              float blendFactor = 0.0f);

  glm::vec3 getBoneModelPosition(const std::string &name) const;
  std::vector<glm::mat4> getFinalBoneMatrices();

private:
  std::vector<glm::mat4> m_finalBoneMatrices;
  Animation *m_currentAnimation;
  Animation *m_nextAnimation{nullptr};
  float m_currentTime{0.0f};
  float m_deltaTime;
  float m_nextTime{}, m_blendSeconds{};
};
