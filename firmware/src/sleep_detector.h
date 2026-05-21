#ifndef SLEEP_DETECTOR_H
#define SLEEP_DETECTOR_H

#include <Arduino.h>
#include "imu_sensor.h"

enum SleepState {
    SLEEP_IDLE, SLEEP_FALLING_ASLEEP, SLEEP_DEEP, SLEEP_LIGHT, SLEEP_AWAKE, SLEEP_ENDED
};
enum WindowClass { WINDOW_DEEP, WINDOW_LIGHT, WINDOW_AWAKE };

class SleepDetector {
public:
    void begin();
    void reset();
    bool update(const AccelData& accel);
    SleepState getState() const { return currentState; }
    unsigned long getStateDuration() const;
    void setNoiseFloor(float noise);
    unsigned long getDeepDurationMs() const { return deepDurationMs; }
    unsigned long getLightDurationMs() const { return lightDurationMs; }
    unsigned long getAwakeDurationMs() const { return awakeDurationMs; }
    unsigned long getSessionStartMs() const { return sessionStartMs; }
    unsigned long getMovementCount() const { return movementCount; }
    void endSession();
    bool hasDetectedPresence() const { return bedEntryDetected; }
    void confirmInBed();
    int getFallAsleepProgress() const;

private:
    SleepState currentState = SLEEP_IDLE;
    float windowSum = 0;
    int windowCount = 0;
    unsigned long windowStartMs = 0;
    float prevFiltered = 0;
    int consecutiveDeep = 0, consecutiveLight = 0, consecutiveAwake = 0;
    float thresholdDeep, thresholdLight;
    unsigned long stateEnterMs = 0;
    unsigned long deepDurationMs = 0, lightDurationMs = 0, awakeDurationMs = 0;
    unsigned long sessionStartMs = 0;
    unsigned long movementCount = 0;
    SleepState prevStateForTracking = SLEEP_IDLE;
    bool bedEntryDetected = false;
    WindowClass classifyWindow(float avgMovement);
    void processStateTransition(WindowClass wc);
    void accumulateStateDuration(SleepState oldState);
    const char* stateName(SleepState s);
};

#endif
