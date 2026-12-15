#include "audio_engine.hpp"

#include <iostream>
#include <miniaudio.h>

AudioEngine::AudioEngine() : m_engine{std::make_unique<ma_engine>()} {
  if (ma_engine_init(nullptr, m_engine.get()) != MA_SUCCESS) {
    std::cerr << "AudioEngine: no output device, continuting without sound"
              << "\n";
    return;
  }
  m_ok = true;
}

bool AudioEngine::ok() const { return m_ok; }

ma_engine *AudioEngine::handle() { return m_engine.get(); }

void AudioEngine::setListener(const glm::vec3 &pos, const glm::vec3 &forward,
                              const glm::vec3 &up) {
  if (!m_ok)
    return;
  ma_engine_listener_set_position(m_engine.get(), 0, pos.x, pos.y, pos.z);
  ma_engine_listener_set_direction(m_engine.get(), 0, forward.x, forward.y,
                                   forward.z);
  ma_engine_listener_set_world_up(m_engine.get(), 0, up.x, up.y, up.z);
}

void AudioEngine::setMasterVolume(float volume) {
  if (m_ok)
    ma_engine_set_volume(m_engine.get(), volume);
}

void AudioEngine::playOneShot(const std::string &file) {
  if (m_ok)
    ma_engine_play_sound(m_engine.get(), file.c_str(), nullptr);
}

AudioEngine::~AudioEngine() {
  if (m_ok)
    ma_engine_uninit(m_engine.get());
}