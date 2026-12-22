#pragma once

#include "animation.hpp"

#include <memory>
#include <vector>

class Animator {
public:
  Animator(std::unique_ptr<Animation> animation);

  void updateAnimation(float dt);
  void playAnimation(std::unique_ptr<Animation> pAnimation);

  void calculateBoneTransform(const AssimpNodeData *node,
                              glm::mat4 parentTransform);

  std::vector<glm::mat4> getFinalBoneMatrices();

private:
  std::vector<glm::mat4> m_finalBoneMatrices;
  std::unique_ptr<Animation> m_currentAnimation;
  float m_currentTime{0.0f};
  float m_deltaTime;
};