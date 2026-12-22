#pragma once

#include "bone.hpp"
#include "bone_info.hpp"
#include "model.hpp"

#include <assimp/anim.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

struct AssimpNodeData {
  glm::mat4 trnasformation;
  std::string name;
  int childrenCount;
  std::vector<AssimpNodeData> children;
};

class Animation {
public:
  Animation() = default;

  Animation(const std::string &animationPath, Model &model);

  Bone *findBone(const std::string &name);

  float getTicksPerSecond();
  float getDuration();
  const AssimpNodeData &getRootNode();
  const std::map<std::string, BoneInfo> &getBoneIdMap();

private:
  void readMissingBones(const aiAnimation *animation, Model &model);
  void readHeirarchyData(AssimpNodeData &dest, const aiNode *src);

  float m_duration;
  int m_ticksPerSecond;
  std::vector<Bone> m_bones;
  AssimpNodeData m_rootNode;
  std::map<std::string, BoneInfo> m_boneInfo;
};