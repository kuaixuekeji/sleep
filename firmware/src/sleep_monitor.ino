/*
 * GoodNight - M5Stick S3 Sleep Monitor
 * 无感睡眠监测 + 智能家居联动
 */
#include <M5Unified.h>
#include "config.h"
#include "imu_sensor.h"
#include "sleep_detector.h"
#include "sleep_session.h"
#include "audio_player.h"
#include "ble_controller.h"
#include "wifi_manager.h"
#include "storage.h"
#include "display.h"

IMUSensor imu;
SleepDetector detector;
SleepSession session;
AudioPlayer audio;
BLEController ble;
WiFiManager wifi;
Storage storage;
Display display;

enum SystemState { SYS_IDLE, SYS_MONITORING, SYS_SUMMARY, SYS_ERROR };
SystemState sysState = SYS_IDLE;
unsigned long lastSampleUs = 0;
bool sleepOnsetHandled = false, wakeHandled = false;

// Robust button check: direct GPIO read with debounce
// M5Stick S3 BtnA = GPIO 0, active LOW
bool btnPressed() {
    static bool lastState = true;
    static unsigned long lastDebounce = 0;
    bool reading = digitalRead(0);
    if (reading != lastState) lastDebounce = millis();
    if (millis() - lastDebounce > 30) {
        if (!reading && lastState) { lastState = reading; return true; } // falling edge
    }
    lastState = reading;
    return false;
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    delay(300);
    Serial.println("\n=== GoodNight Sleep Monitor ===");
    Serial.printf("Firmware: %s  Device: %s\n", FIRMWARE_VERSION, DEVICE_ID);

    pinMode(0, INPUT_PULLUP);  // BtnA GPIO
    storage.begin();
    display.begin();
    display.showIdle();

    if (!imu.begin()) { Serial.println("IMU FAIL"); display.showError("IMU failed"); sysState = SYS_ERROR; return; }
    detector.begin();
    detector.setNoiseFloor(imu.getNoiseFloor());
    Serial.printf("[Setup] Noise floor: %.4f  ThD=%.3f ThL=%.3f\n", imu.getNoiseFloor(), DELTA_THRESHOLD_DEEP, DELTA_THRESHOLD_LIGHT);

    audio.begin();
    ble.begin();
    String mac = storage.getBleMac();
    if (mac.length() > 0) ble.pair(mac.c_str());
    wifi.begin();
    Serial.println("[Setup] Ready. Press M5 button.");
}

void loop() {
    M5.update();
    audio.loop(); ble.loop(); wifi.loop();

    switch (sysState) {
    case SYS_IDLE: if (btnPressed()) startMonitoring(); break;
    case SYS_MONITORING: handleMonitoring(); break;
    case SYS_SUMMARY: if (btnPressed()) { display.showIdle(); sysState = SYS_IDLE; } break;
    case SYS_ERROR: delay(1000); break;
    }
}

void startMonitoring() {
    Serial.println("[System] Start monitoring");
    session.begin(storage.getUsername().c_str());
    detector.begin();
    detector.setNoiseFloor(imu.getNoiseFloor());
    audio.play(NOISE_RAIN);
    audio.setAutoOff(storage.getNoiseDuration());
    sysState = SYS_MONITORING;
    sleepOnsetHandled = false; wakeHandled = false;
}

void handleMonitoring() {
    if (btnPressed()) {
        Serial.println("[System] Manual stop");
        audio.stop(); session.end(); detector.endSession(); uploadSessionData();
        wakeHandled = true; sysState = SYS_SUMMARY; return;
    }

    unsigned long now = micros();
    if (now - lastSampleUs >= 1000000 / SAMPLE_RATE_HZ) {
        lastSampleUs = now;
        AccelData accel = imu.readAccel();
        detector.update(accel);
        session.update(detector.getState());
    }

    static unsigned long lastDisp = 0;
    if (millis() - lastDisp > 1000) {
        lastDisp = millis();
        unsigned long elap = 0;
        if (detector.getSessionStartMs() > 0) elap = (millis() - detector.getSessionStartMs()) / 60000;
        display.showMonitoring(detector.getState(), elap, detector.hasDetectedPresence(), detector.getFallAsleepProgress());
    }

    if (!sleepOnsetHandled && detector.getState() == SLEEP_DEEP) {
        ble.sendCommand(SWITCH_OFF);
        sleepOnsetHandled = true;
    }
    if (detector.getState() == SLEEP_ENDED && !wakeHandled) {
        audio.stop(); ble.sendCommand(SWITCH_ON); session.end(); uploadSessionData();
        wakeHandled = true; sysState = SYS_SUMMARY;
    }
}

void uploadSessionData() {
    String json = session.toJson();
    Serial.printf("[Upload] %s\n", json.c_str());
    if (wifi.uploadData(json)) Serial.println("[Upload] OK");
    else Serial.printf("[Upload] Queued (%d)\n", wifi.getQueueSize());
}
