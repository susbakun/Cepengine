#include "animator.hpp"
#include "bone.hpp"
#include "glslprogram.hpp"

#include <cmath>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>
#include <string>

namespace {
glm::mat4 blendTransforms(const glm::mat4 &a, const glm::mat4 &b, float t) {
  glm::vec3 sa, sb, pa, pb, skew;
  glm::quat ra, rb;
  glm::vec4 persp;
  glm::decompose(a, sa, ra, pa, skew, persp);
  glm::decompose(b, sb, rb, pb, skew, persp);
  return glm::translate(glm::mat4{1.0f}, glm::mix(pa, pb, t)) *
         glm::toMat4(glm::slerp(ra, rb, t)) *
         glm::scale(glm::mat4{1.0f}, glm::mix(sa, sb, t));
}
} // namespace

Animator::Animator(Animation *animation) : m_currentAnimation{animation} {
  m_finalBoneMatrices.resize(100, glm::mat4(1.0f));
}

void Animator::crossFadeTo(Animation *next, float seconds) {
  if (next == m_currentAnimation || next == m_nextAnimation)
    return;

  m_nextAnimation = next;
  m_nextTime = 0.0f;
  m_blendSeconds = seconds;
}

void Animator::updateAnimation(float dt, float blendFactor) {
  m_deltaTime = dt;
  if (m_currentAnimation) {
    m_currentTime += m_currentAnimation->getTicksPerSecond() * dt;
    m_currentTime = fmod(m_currentTime, m_currentAnimation->getDuration());

    if (m_nextAnimation) {
      m_nextTime = fmod(m_nextTime + m_nextAnimation->getTicksPerSecond() * dt,
                        m_nextAnimation->getDuration());
      // m_blend += dt;
      // if (m_blend >= 1.0f) {
      //   m_currentAnimation = m_nextAnimation;
      //   m_currentTime = m_nextTime;
      //   m_nextAnimation = nullptr;
      // }
    }

    calculateBoneTransform(&m_currentAnimation->getRootNode(), glm::mat4(1.0f),
                           blendFactor);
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
                                      glm::mat4 parentTransform,
                                      float blendFactor) {

  std::string nodeName{node->name};
  glm::mat4 nodeTransform{node->trnasformation};

  Bone *bone{m_currentAnimation->findBone(nodeName)};

  if (bone) {
    bone->update(m_currentTime);
    nodeTransform = bone->getLocalTransform();
  }

  if (m_nextAnimation) {
    glm::mat4 nextTransform{node->trnasformation};
    if (Bone * next{m_nextAnimation->findBone(nodeName)}) {
      next->update(m_nextTime);
      nextTransform = next->getLocalTransform();
    }
    nodeTransform = blendTransforms(nodeTransform, nextTransform, blendFactor);
  }

  glm::mat4 globalTransformation{parentTransform * nodeTransform};

  const auto &boneInfoMap{m_currentAnimation->getBoneIdMap()};
  if (boneInfoMap.find(nodeName) != boneInfoMap.end()) {
    int index{boneInfoMap.find(nodeName)->second.id};
    glm::mat4 offset{boneInfoMap.find(nodeName)->second.offset};
    m_finalBoneMatrices[index] = globalTransformation * offset;
  }

  for (int i{}; i < node->childrenCount; i++)
    calculateBoneTransform(&node->children[i], globalTransformation,
                           blendFactor);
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
