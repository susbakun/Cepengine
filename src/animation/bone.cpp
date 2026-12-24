#include "bone.hpp"
#include "assimp_helpers.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

Bone::Bone(const std::string &name, int id, const aiNodeAnim *channel)
    : m_name{name}, m_id{id} {
  m_numPositions = channel->mNumPositionKeys;
  for (int positionIndex{}; positionIndex < m_numPositions; positionIndex++) {
    aiVector3D aiPosition{channel->mPositionKeys[positionIndex].mValue};
    float timeStamp{
        static_cast<float>(channel->mPositionKeys[positionIndex].mTime)};
    KeyPosition data;
    data.position = AssimpHelpers::getGLMVec(aiPosition);
    data.timeStamp = timeStamp;
    m_positions.push_back(data);
  }

  m_numRotations = channel->mNumRotationKeys;
  for (int rotationIndex{}; rotationIndex < m_numRotations; rotationIndex++) {
    aiQuaternion aiOrientation{channel->mRotationKeys[rotationIndex].mValue};
    float timeStamp{
        static_cast<float>(channel->mRotationKeys[rotationIndex].mTime)};
    KeyRotation data;
    data.orientation = AssimpHelpers::getGLMQuat(aiOrientation);
    data.timeStamp = timeStamp;
    m_rotations.push_back(data);
  }

  m_numScales = channel->mNumScalingKeys;
  for (int scaleIndex{}; scaleIndex < m_numScales; scaleIndex++) {
    aiVector3D scale{channel->mScalingKeys[scaleIndex].mValue};
    float timeStamp{
        static_cast<float>(channel->mScalingKeys[scaleIndex].mTime)};
    KeyScale data;
    data.scale = AssimpHelpers::getGLMVec(scale);
    data.timeStamp = timeStamp;
    m_scales.push_back(data);
  }
}

void Bone::update(float animationTime) {
  glm::mat4 translation{interpolatePosition(animationTime)};
  glm::mat4 rotation{interpolateRotation(animationTime)};
  glm::mat4 scale{interpolateScaling(animationTime)};
  m_localTransform = translation * rotation * scale;
}

glm::mat4 Bone::getLocalTransform() { return m_localTransform; }

std::string Bone::getBoneName() const { return m_name; }

int Bone::getBoneId() { return m_id; }

int Bone::getPositionIndex(float animationTime) {
  for (int index{}; index < m_numPositions - 1; index++) {
    if (animationTime < m_positions[index + 1].timeStamp)
      return index;
  }
  assert(0);
}

int Bone::getRotationIndex(float animationTime) {
  for (int index{}; index < m_numRotations - 1; index++) {
    if (animationTime < m_rotations[index + 1].timeStamp)
      return index;
  }
  assert(0);
}

int Bone::getScaleIndex(float animationTime) {
  for (int index{}; index < m_numScales - 1; index++) {
    if (animationTime < m_scales[index + 1].timeStamp)
      return index;
  }
  assert(0);
}

float Bone::getScaleFactor(float lastTimeStamp, float nextTimeStamp,
                           float animationTime) {
  float scaleFactor{0.0f};
  float midWayLength{animationTime - lastTimeStamp};
  float framesDiff{nextTimeStamp - lastTimeStamp};
  scaleFactor = midWayLength / framesDiff;
  return scaleFactor;
}

glm::mat4 Bone::interpolatePosition(float animationTime) {
  if (m_numPositions == 1)
    return glm::translate(glm::mat4(1.0f), m_positions[0].position);

  int p0Index{getPositionIndex(animationTime)};
  int p1Index{p0Index + 1};
  float scaleFactor{getScaleFactor(m_positions[p0Index].timeStamp,
                                   m_positions[p1Index].timeStamp,
                                   animationTime)};
  glm::vec3 finalPosition{glm::mix(m_positions[p0Index].position,
                                   m_positions[p1Index].position, scaleFactor)};
  return glm::translate(glm::mat4(1.0f), finalPosition);
}

glm::mat4 Bone::interpolateRotation(float animationTime) {
  if (m_numRotations == 1) {
    auto rotation{glm::normalize(m_rotations[0].orientation)};
    return glm::toMat4(rotation);
  }

  int p0Index{getRotationIndex(animationTime)};
  int p1Index{p0Index + 1};
  float scaleFactor{getScaleFactor(m_rotations[p0Index].timeStamp,
                                   m_rotations[p1Index].timeStamp,
                                   animationTime)};
  glm::quat finalRotation{glm::slerp(m_rotations[p0Index].orientation,
                                     m_rotations[p1Index].orientation,
                                     scaleFactor)};
  finalRotation = glm::normalize(finalRotation);
  return glm::toMat4(finalRotation);
}

glm::mat4 Bone::interpolateScaling(float animationTime) {
  if (m_numScales == 1)
    return glm::scale(glm::mat4(1.0f), m_scales[0].scale);

  int p0Index{getScaleIndex(animationTime)};
  int p1Index{p0Index + 1};
  float scaleFactor{getScaleFactor(m_scales[p0Index].timeStamp,
                                   m_scales[p1Index].timeStamp, animationTime)};
  glm::vec3 finalScale{
      glm::mix(m_scales[p0Index].scale, m_scales[p1Index].scale, scaleFactor)};
  return glm::scale(glm::mat4(1.0f), finalScale);
}
