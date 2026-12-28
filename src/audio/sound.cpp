#include "sound.hpp"

#include <iostream>
#include <miniaudio.h>

Sound::Sound(AudioEngine &audioEngine, const std::string &file, unsigned flags)
    : m_sound{std::make_unique<ma_sound>()} {
  if (!audioEngine.ok())
    return;

  ma_uint32 maFlags{0};
  if (flags & Stream)
    maFlags |= MA_SOUND_FLAG_STREAM;
  if (!(flags & Spatial))
    maFlags |= MA_SOUND_FLAG_NO_SPATIALIZATION;

  if (ma_sound_init_from_file(audioEngine.handle(), file.c_str(), maFlags,
                              nullptr, nullptr, m_sound.get()) != MA_SUCCESS) {
    std::cerr << "Audio: failed to load " << file << "\n";
    return;
  }
  ma_sound_set_looping(m_sound.get(), (flags & Loop) ? MA_TRUE : MA_FALSE);
  m_ok = true;
}

void Sound::play() {
  if (m_ok) {
    ma_sound_reset_stop_time_and_fade(m_sound.get());
    ma_sound_start(m_sound.get());
  }
}

void Sound::stop() {
  if (m_ok)
    ma_sound_stop_with_fade_in_milliseconds(m_sound.get(), 1000);
}

bool Sound::isPlaying() {
  if (m_ok)
    return ma_sound_is_playing(m_sound.get());

  return false;
}

void Sound::restart() {
  if (m_ok) {
    stop();
    ma_sound_seek_to_pcm_frame(m_sound.get(), 0);
    play();
  }
}

void Sound::setVolume(float volume) {
  if (m_ok)
    ma_sound_set_volume(m_sound.get(), volume);
}

void Sound::setPosition(const glm::vec3 &pos) {
  if (m_ok)
    ma_sound_set_position(m_sound.get(), pos.x, pos.y, pos.z);
}

void Sound::setRange(float minDist, float maxDist) {
  if (!m_ok)
    return;
  ma_sound_set_attenuation_model(m_sound.get(), ma_attenuation_model_linear);
  ma_sound_set_min_distance(m_sound.get(), minDist); // full volume inside this
  ma_sound_set_max_distance(m_sound.get(), maxDist); // silent beyond this
}

Sound::~Sound() {
  if (m_ok)
    ma_sound_uninit(m_sound.get());
}
