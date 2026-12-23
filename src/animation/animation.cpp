#include "animation.hpp"
#include "assimp_helpers.hpp"

#include <algorithm>
#include <assimp/Importer.hpp>
#include <cassert>

Animation::Animation(const std::string &animationPath, Model &model) {
  Assimp::Importer importer;
  const aiScene *scene{importer.ReadFile(animationPath, aiProcess_Triangulate)};
  assert(scene && scene->mRootNode);
  assert(scene->HasAnimations());
  auto animation{scene->mAnimations[0]};
  m_duration = animation->mDuration;
  m_ticksPerSecond = animation->mTicksPerSecond;
  readHeirarchyData(m_rootNode, scene->mRootNode);
  readMissingBones(animation, model);
}

Bone *Animation::findBone(const std::string &name) {
  auto iter{std::find_if(m_bones.begin(), m_bones.end(), [&](const Bone &bone) {
    return bone.getBoneName() == name;
  })};

  if (iter == m_bones.end())
    return nullptr;
  else
    return &(*iter);
}

float Animation::getTicksPerSecond() { return m_ticksPerSecond; }

float Animation::getDuration() { return m_duration; }

const AssimpNodeData &Animation::getRootNode() { return m_rootNode; }

const std::map<std::string, BoneInfo> &Animation::getBoneIdMap() {
  return m_boneInfo;
}

void Animation::readMissingBones(const aiAnimation *animation, Model &model) {
  int size{static_cast<int>(animation->mNumChannels)};

  auto &boneInfoMap{model.getBoneInfoMap()};
  int &boneCount{model.getBoneCount()};

  for (int i{}; i < size; i++) {
    auto channel{animation->mChannels[i]};
    std::string boneName{channel->mNodeName.data};

    if (boneInfoMap.find(boneName) == boneInfoMap.end()) {
      boneInfoMap[boneName].id = boneCount;
      boneCount++;
    }
    m_bones.emplace_back(channel->mNodeName.data,
                         boneInfoMap[channel->mNodeName.data].id, channel);
  }
  m_boneInfo = boneInfoMap;
}

void Animation::readHeirarchyData(AssimpNodeData &dest, const aiNode *src) {
  assert(src);

  dest.name = src->mName.data;
  dest.trnasformation =
      AssimpHelpers::convertMatrixToGLMFormat(src->mTransformation);
  dest.childrenCount = src->mNumChildren;

  for (int i{}; i < src->mNumChildren; i++) {
    AssimpNodeData newData;
    readHeirarchyData(newData, src->mChildren[i]);
    dest.children.push_back(newData);
  }
}
