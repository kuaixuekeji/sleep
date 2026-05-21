#ifndef DISPLAY_H
#define DISPLAY_H
#include <Arduino.h>
#include "sleep_detector.h"
#include "sleep_session.h"
class Display {
public:
    bool begin();
    void showIdle();
    void showMonitoring(SleepState state, unsigned long elapsedMin, bool presenceDetected, int fallAsleepPct=0);
    void showSession(const SleepRecord& record);
    void showError(const char* msg);
    void clear(); void sleep(); void wake();
private:
    bool backlightOn = true;
};
#endif
