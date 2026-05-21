#ifndef DISPLAY_H
#define DISPLAY_H
#include <Arduino.h>
#include "sleep_detector.h"
#include "sleep_session.h"
class Display {
public:
    bool begin();
    void showIdle(bool wifiConnected);
    void showMonitoring(SleepState state, unsigned long elapsedMin, bool presenceDetected, int fallAsleepPct=0, bool wifiConnected=false);
    void showSession(const SleepRecord& record);
    void showConfirmExit();
    void showError(const char* msg);
    void clear(); void sleep(); void wake();
private:
    bool backlightOn = true;
};
#endif
