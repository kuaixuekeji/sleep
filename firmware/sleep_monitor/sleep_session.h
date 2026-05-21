#ifndef SLEEP_SESSION_H
#define SLEEP_SESSION_H
#include <Arduino.h>
#include "sleep_detector.h"

struct SleepRecord {
    char username[32], date[11], sleep_time[6], wake_time[6];
    uint16_t total_duration_minutes, deep_duration_minutes, light_duration_minutes, awake_duration_minutes;
    uint16_t movement_count;
    uint8_t score;
    char score_tier[16];
    bool white_noise_used;
    char white_noise_type[16], device_id[32], firmware_version[16], recorded_at[26];
};

class SleepSession {
public:
    void begin(const char* username);
    void update(SleepState state);
    void end();
    bool isActive() const { return active; }
    bool isEnded() const { return ended; }
    bool isSleepOnset() const;
    SleepRecord getRecord();
    String toJson();
private:
    bool active = false, ended = false, sleepOnsetFired = false;
    char username[32];
    unsigned long sessionStartMs = 0, sleepTimeMs = 0, wakeTimeMs = 0;
    unsigned long deepMs = 0, lightMs = 0, awakeMs = 0;
    uint16_t movements = 0;
    bool noiseUsed = false; char noiseType[16] = {0};
    uint8_t calculateScore();
    void getTimeStr(char* buf, size_t len, unsigned long msFromMidnight);
    void getDateStr(char* buf, size_t len);
};
#endif
