#include "animator.hpp"
#include "bone.hpp"
#include <cmath>
#include <string>

Animator::Animator(std::unique_ptr<Animation> animation)
    : m_currentAnimation{std::move(animation)} {
  m_finalBoneMatrices.resize(100, glm::mat4(1.0f));
}

void Animator::updateAnimation(float dt) {
  m_deltaTime = dt;
  if (m_currentAnimation) {
    m_currentTime += m_currentAnimation->getTicksPerSecond() * dt;
    m_currentTime = fmod(m_currentTime, m_currentAnimation->getDuration());
    calculateBoneTransform(&m_currentAnimation->getRootNode(), glm::mat4(1.0f));
  }
}

void Animator::playAnimation(std::unique_ptr<Animation> pAnimation) {
  m_currentAnimation = std::move(pAnimation);
  m_currentTime = 0.0f;
}

void Animator::calculateBoneTransform(const AssimpNodeData *node,
                                      glm::mat4 parentTransform) {
  std::string nodeName{node->name};
  glm::mat4 nodeTransform{node->trnasformation};

  Bone *bone{m_currentAnimation->findBone(nodeName)};

  if (bone) {
    bone->update(m_currentTime);
    nodeTransform = bone->getLocalTransform();
  }

  glm::mat4 globalTransformation{parentTransform * nodeTransform};

  auto boneInfoMap{m_currentAnimation->getBoneIdMap()};
  if (boneInfoMap.find(nodeName) != boneInfoMap.end()) {
    int index{boneInfoMap[nodeName].id};
    glm::mat4 offset{boneInfoMap[nodeName].offset};
    m_finalBoneMatrices[index] = globalTransformation * offset;
  }

  for (int i{}; i < node->childrenCount; i++)
    calculateBoneTransform(&node->children[i], globalTransformation);
}

std::vector<glm::mat4> Animator::getFinalBoneMatrices() {
  return m_finalBoneMatrices;
}