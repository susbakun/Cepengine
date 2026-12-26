#pragma once

#include "animation.hpp"

#include <vector>

class GLSLProgram;

class Animator {
public:
  Animator(Animation *animation);

  void updateAnimation(float dt);

  float getTime() const;
  void setTime(float t);
  void reset();
  float getDuration() const;

  void playAnimation(Animation *pAnimation);

  void use(GLSLProgram &program);

  void calculateBoneTransform(const AssimpNodeData *node,
                              glm::mat4 parentTransform);

  glm::vec3 getBoneModelPosition(const std::string &name) const;
  std::vector<glm::mat4> getFinalBoneMatrices();

private:
  std::vector<glm::mat4> m_finalBoneMatrices;
  Animation *m_currentAnimation;
  float m_currentTime{0.0f};
  float m_deltaTime;
};
