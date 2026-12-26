#include "animator.hpp"
#include "bone.hpp"
#include "glslprogram.hpp"

#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>
#include <string>

Animator::Animator(Animation *animation) : m_currentAnimation{animation} {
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

float Animator::getTime() const { return m_currentTime; }

void Animator::setTime(float t) { m_currentTime = t; }

void Animator::reset() { setTime(0.0f); }

float Animator::getDuration() const {
  return m_currentAnimation ? m_currentAnimation->getDuration() : 0.0f;
}

void Animator::playAnimation(Animation *pAnimation) {
  m_currentAnimation = pAnimation;
  m_currentTime = 0.0f;
}

void Animator::use(GLSLProgram &program) {
  program.use();
  for (int i{}; i < m_finalBoneMatrices.size(); i++) {
    program.setUniform("FinalBonesMatrices[" + std::to_string(i) + "]",
                       m_finalBoneMatrices[i]);
  }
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

  const auto &boneInfoMap{m_currentAnimation->getBoneIdMap()};
  if (boneInfoMap.find(nodeName) != boneInfoMap.end()) {
    int index{boneInfoMap.find(nodeName)->second.id};
    glm::mat4 offset{boneInfoMap.find(nodeName)->second.offset};
    m_finalBoneMatrices[index] = globalTransformation * offset;
  }

  for (int i{}; i < node->childrenCount; i++)
    calculateBoneTransform(&node->children[i], globalTransformation);
}

glm::vec3 Animator::getBoneModelPosition(const std::string &name) const {
  const auto &boneInfoMap{m_currentAnimation->getBoneIdMap()};
  const auto it{boneInfoMap.find(name)};
  if (it == boneInfoMap.end())
    return glm::vec3{0.0f};

  const glm::mat4 global{m_finalBoneMatrices[it->second.id] *
                         glm::inverse(it->second.offset)};
  return glm::vec3{global[3]};
}

std::vector<glm::mat4> Animator::getFinalBoneMatrices() {
  return m_finalBoneMatrices;
}
