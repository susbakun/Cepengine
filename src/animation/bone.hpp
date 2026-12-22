#pragma once

#include <assimp/anim.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>

struct KeyPosition {
  glm::vec3 position;
  float timeStamp;
};

struct KeyRotation {
  glm::quat orientation;
  float timeStamp;
};

struct KeyScale {
  glm::vec3 scale;
  float timeStamp;
};

class Bone {
public:
  Bone(const std::string &name, int id, const aiNodeAnim *channel);

  void update(float animationTime);

  glm::mat4 getLocalTransform();
  std::string getBoneName() const;
  int getBoneId();

  int getPositionIndex(float animationTime);
  int getRotationIndex(float animationTime);
  int getScaleIndex(float animationTime);

private:
  float getScaleFactor(float lastTimeStamp, float nextTimeStamp,
                       float animationTime);

  glm::mat4 interpolatePosition(float animationTime);
  glm::mat4 interpolateRotation(float animationTime);
  glm::mat4 interpolateScaling(float animationTime);

  std::vector<KeyPosition> m_positions;
  std::vector<KeyRotation> m_rotations;
  std::vector<KeyScale> m_scales;
  int m_numPositions;
  int m_numRotations;
  int m_numScales;

  glm::mat4 m_localTransform{1.0};
  std::string m_name;
  int m_id;
};