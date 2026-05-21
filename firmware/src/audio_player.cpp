#include "audio_player.h"
#include "config.h"
#include <M5Unified.h>

bool AudioPlayer::begin() { playing = false; return true; }
bool AudioPlayer::play(NoiseType type) { if (playing) stop(); currentNoise = type; startedAtMs = millis(); playing = true; Serial.printf("[Audio] Play %s\n", getFileName(type)); return true; }
void AudioPlayer::stop() { if (!playing) return; playing = false; Serial.println("[Audio] Stop"); }
void AudioPlayer::setAutoOff(uint16_t m) { autoOffMinutes = m; }
void AudioPlayer::loop() { if (playing && autoOffMinutes > 0 && (millis() - startedAtMs) / 60000 >= autoOffMinutes) stop(); }
void AudioPlayer::setVolume(uint8_t v) {}
const char* AudioPlayer::getFileName(NoiseType t) { return t == NOISE_RAIN ? "/rain.wav" : t == NOISE_STREAM ? "/stream.wav" : "/forest.wav"; }
