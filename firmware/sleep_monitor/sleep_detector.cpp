#include "sleep_detector.h"
#include "config.h"

void SleepDetector::begin() { reset(); thresholdDeep = DELTA_THRESHOLD_DEEP; thresholdLight = DELTA_THRESHOLD_LIGHT; }

void SleepDetector::reset() {
    currentState = SLEEP_FALLING_ASLEEP;
    windowSum = 0; windowCount = 0; windowStartMs = millis();
    prevFiltered = 0;
    consecutiveDeep = consecutiveLight = consecutiveAwake = 0;
    deepDurationMs = lightDurationMs = awakeDurationMs = 0;
    sessionStartMs = 0; movementCount = 0;
    prevStateForTracking = SLEEP_IDLE; stateEnterMs = millis();
    bedEntryDetected = false;
}

void SleepDetector::setNoiseFloor(float noise) {
    float scale = noise / 0.02f;
    if (scale > 1.0f) {
        thresholdDeep *= scale; thresholdLight *= scale;
        if (thresholdDeep > DELTA_THRESHOLD_DEEP * 2.0f) thresholdDeep = DELTA_THRESHOLD_DEEP * 2.0f;
        if (thresholdLight > DELTA_THRESHOLD_LIGHT * 2.0f) thresholdLight = DELTA_THRESHOLD_LIGHT * 2.0f;
    }
}

bool SleepDetector::update(const AccelData& accel) {
    if (currentState == SLEEP_IDLE || currentState == SLEEP_ENDED) return false;
    float dynamicMag = fabs(accel.magnitude - 1.0f);
    float filtered = LOWPASS_ALPHA * dynamicMag + (1.0f - LOWPASS_ALPHA) * prevFiltered;
    prevFiltered = filtered;
    windowSum += filtered;
    windowCount++;
    if (windowCount >= WINDOW_SIZE_SAMPLES) {
        float avgMovement = windowSum / windowCount;
        static int dbg = 0;
        if (++dbg % 5 == 0) Serial.printf("[Det] avg=%.4f Dth=%.3f Lth=%.3f st=%d pr=%d\n", avgMovement, thresholdDeep, thresholdLight, currentState, bedEntryDetected);
        processStateTransition(classifyWindow(avgMovement));
        windowSum = 0; windowCount = 0; windowStartMs = millis();
        return true;
    }
    return false;
}

WindowClass SleepDetector::classifyWindow(float avgMovement) {
    if (avgMovement < thresholdDeep) return WINDOW_DEEP;
    if (avgMovement < thresholdLight) return WINDOW_LIGHT;
    return WINDOW_AWAKE;
}

void SleepDetector::processStateTransition(WindowClass wc) {
    if (wc == WINDOW_DEEP) { consecutiveDeep++; consecutiveLight = 0; consecutiveAwake = 0; }
    else if (wc == WINDOW_LIGHT) { consecutiveDeep = max(0, consecutiveDeep - 2); consecutiveLight++; consecutiveAwake = 0; }
    else { consecutiveDeep = 0; consecutiveLight = 0; consecutiveAwake++; }

    SleepState newState = currentState;
    switch (currentState) {
    case SLEEP_FALLING_ASLEEP:
        // bedEntryDetected now set by dedicated bed entry logic in update()
        if (bedEntryDetected && consecutiveDeep >= FALLING_ASLEEP_WINDOWS) newState = SLEEP_DEEP;
        break;
    case SLEEP_DEEP:
        if (consecutiveLight >= DEEP_TO_LIGHT_WINDOWS) newState = SLEEP_LIGHT;
        else if (consecutiveAwake >= LIGHT_TO_AWAKE_WINDOWS) newState = SLEEP_AWAKE;
        break;
    case SLEEP_LIGHT:
        if (consecutiveDeep >= LIGHT_TO_DEEP_WINDOWS) newState = SLEEP_DEEP;
        else if (consecutiveAwake >= LIGHT_TO_AWAKE_WINDOWS) newState = SLEEP_AWAKE;
        break;
    case SLEEP_AWAKE:
        if (consecutiveLight >= AWAKE_TO_LIGHT_WINDOWS) newState = SLEEP_LIGHT;
        else if (consecutiveAwake >= WAKE_SUSTAINED_MINUTES * 60) newState = SLEEP_ENDED;
        break;
    default: break;
    }
    if (newState != currentState) {
        accumulateStateDuration(currentState);
        Serial.printf("[State] %s -> %s\n", stateName(currentState), stateName(newState));
        currentState = newState; stateEnterMs = millis();
    }
    if (wc == WINDOW_AWAKE) movementCount++;
}

void SleepDetector::accumulateStateDuration(SleepState s) {
    unsigned long d = millis() - stateEnterMs;
    if (s == SLEEP_DEEP) deepDurationMs += d;
    else if (s == SLEEP_LIGHT) lightDurationMs += d;
    else if (s == SLEEP_AWAKE) awakeDurationMs += d;
}

unsigned long SleepDetector::getStateDuration() const { return millis() - stateEnterMs; }

int SleepDetector::getFallAsleepProgress() const {
    if (!bedEntryDetected || FALLING_ASLEEP_WINDOWS <= 0) return 0;
    int pct = consecutiveDeep * 100 / FALLING_ASLEEP_WINDOWS;
    return min(100, pct);
}

void SleepDetector::confirmInBed() { bedEntryDetected = true; Serial.println("[Det] Manual IN BED"); }
void SleepDetector::endSession() { accumulateStateDuration(currentState); currentState = SLEEP_ENDED; }

const char* SleepDetector::stateName(SleepState s) {
    switch (s) {
        case SLEEP_IDLE: return "IDLE";
        case SLEEP_FALLING_ASLEEP: return "FALLING_ASLEEP";
        case SLEEP_DEEP: return "DEEP";
        case SLEEP_LIGHT: return "LIGHT";
        case SLEEP_AWAKE: return "AWAKE";
        case SLEEP_ENDED: return "ENDED";
        default: return "?";
    }
}
