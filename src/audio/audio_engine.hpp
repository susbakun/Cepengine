#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <string>

struct ma_engine;

class AudioEngine {
public:
  AudioEngine();
  ~AudioEngine();
  AudioEngine(const AudioEngine &) = delete;
  AudioEngine &operator=(const AudioEngine &) = delete;

  bool ok() const;
  ma_engine *handle();

  void setListener(const glm::vec3 &pos, const glm::vec3 &forward,
                   const glm::vec3 &up);
  void setMasterVolume(float volume);
  void playOneShot(const std::string &file); // fire and forget

private:
  std::unique_ptr<ma_engine> m_engine;
  bool m_ok{false};
};