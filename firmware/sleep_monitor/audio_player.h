#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H
#include <Arduino.h>
enum NoiseType { NOISE_RAIN, NOISE_STREAM, NOISE_FOREST, NOISE_COUNT };
class AudioPlayer {
public:
    bool begin();
    bool play(NoiseType type);
    void stop();
    void setAutoOff(uint16_t minutes);
    void loop();
    bool isPlaying() const { return playing; }
    NoiseType currentType() const { return currentNoise; }
    void setVolume(uint8_t vol);
private:
    bool playing = false;
    NoiseType currentNoise = NOISE_RAIN;
    unsigned long startedAtMs = 0;
    uint16_t autoOffMinutes = 0;
    const char* getFileName(NoiseType t);
};
#endif
