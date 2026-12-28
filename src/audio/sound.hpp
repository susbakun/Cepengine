#pragma once

#include "audio_engine.hpp"
#include <memory>

struct ma_sound;

class Sound {
public:
  enum Flags : unsigned { None = 0, Loop = 1, Spatial = 2, Stream = 4 };

  Sound(AudioEngine &audioEngine, const std::string &file,
        unsigned flags = None);
  ~Sound();
  Sound(const Sound &) = delete;
  Sound &operator=(const Sound &) = delete;

  void play();
  void stop();
  bool isPlaying();
  void restart();
  void setVolume(float volume);
  void setPosition(const glm::vec3 &pos); // Only matters with Spatial
  void setRange(float minDist, float maxDist);

private:
  std::unique_ptr<ma_sound> m_sound;
  bool m_ok{false};
};
