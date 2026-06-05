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
#include "sensor_debug.h"

IMUSensor imu;
SleepDetector detector;
SleepSession session;
AudioPlayer audio;
BLEController ble;
WiFiManager wifi;
Storage storage;
Display display;
SensorDebug sensorDebug;

enum SystemState { SYS_IDLE, SYS_MONITORING, SYS_CONFIRM_EXIT, SYS_SUMMARY, SYS_ERROR, SYS_DEBUG_MODE };
SystemState sysState = SYS_IDLE;
unsigned long lastSampleUs = 0;
bool sleepOnsetHandled = false, wakeHandled = false;

// Returns true on button RELEASE (click, not press)
bool btnPressed() {
    static bool waiting = false;
    if (M5.BtnA.isPressed()) { waiting = true; return false; }
    if (waiting) { waiting = false; return true; }
    return false;
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    delay(300);
    Serial.println("\n=== GoodNight Sleep Monitor ===");
    Serial.printf("Firmware: %s  Device: %s\n", FIRMWARE_VERSION, DEVICE_ID);

    storage.begin();
    display.begin();
    display.showIdle(wifi.isConnected());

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

    // --- G12 long press (3s) → enter debug from any state ---
    static unsigned long g12DownMs = 0;
    static bool g12Holding = false;

    if (M5.BtnB.isPressed()) {
        if (!g12Holding) {
            g12Holding = true;
            g12DownMs = millis();
            Serial.println("[Btn] G12 pressed - hold 3s for debug");
        }
        if (sysState != SYS_DEBUG_MODE && millis() - g12DownMs > DEBUG_ENTER_HOLD_MS) {
            Serial.println("[System] Enter DEBUG mode");
            sensorDebug.begin();
            sensorDebug.imuRef = &imu;
            sysState = SYS_DEBUG_MODE;
            g12Holding = false;
            while (M5.BtnB.isPressed()) { M5.update(); delay(10); }
            M5.BtnB.wasPressed();  // flush stale press event from entry
            return;
        }
    } else {
        g12Holding = false;
    }

    // --- SYS_DEBUG_MODE: delegate to debug module ---
    if (sysState == SYS_DEBUG_MODE) {
        sensorDebug.loop();
        if (sensorDebug.isExiting()) {
            Serial.println("[System] Exit DEBUG mode");
            display.showIdle(wifi.isConnected());
            sysState = SYS_IDLE;
        }
        return;
    }

    switch (sysState) {
    case SYS_IDLE: if (btnPressed()) startMonitoring(); break;
    case SYS_MONITORING: handleMonitoring(); break;
    case SYS_CONFIRM_EXIT: handleConfirmExit(); break;
    case SYS_SUMMARY:
        if (btnPressed()) {
            display.showIdle(wifi.isConnected());
            sysState = SYS_IDLE;
        }
        break;
    case SYS_ERROR: delay(1000); break;
    case SYS_DEBUG_MODE: break; // handled before switch
    }
}

void startMonitoring() {
    Serial.println("[System] Start monitoring");
    session.begin(storage.getUsername().c_str());
    detector.begin();
    detector.setNoiseFloor(imu.getNoiseFloor());
    detector.confirmInBed();  // button press = manual in-bed confirmation
    audio.play(NOISE_RAIN);
    audio.setAutoOff(storage.getNoiseDuration());
    sysState = SYS_MONITORING;
    sleepOnsetHandled = false; wakeHandled = false;
}

void handleMonitoring() {
    if (btnPressed()) {
        Serial.println("[System] Wake — asking confirm");
        audio.stop();
        // Don't end session yet — user might continue
        display.showConfirmExit();
        sysState = SYS_CONFIRM_EXIT;
        return;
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
        display.showMonitoring(detector.getState(), elap, detector.hasDetectedPresence(), detector.getFallAsleepProgress(), wifi.isConnected());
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

void handleConfirmExit() {
    static bool started = false;
    static unsigned long downMs = 0;

    if (M5.BtnA.isPressed()) {
        if (!started) { started = true; downMs = millis(); }
        if (millis() - downMs > 1500) {
            Serial.println("[System] Long press — submit");
            session.end(); detector.endSession();
            wifi.queueForLater(session.toJson());
            // Direct LCD draw to rule out display function issues
            M5.Lcd.fillScreen(TFT_BLACK);
            M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
            M5.Lcd.setTextSize(2);
            M5.Lcd.setCursor(20, 60);
            M5.Lcd.println("Score saved!");
            M5.Lcd.setTextSize(1);
            M5.Lcd.setCursor(30, 110);
            M5.Lcd.println("Click to return");
            sysState = SYS_SUMMARY;
            started = false;
            // Wait for release to avoid immediate exit
            while (M5.BtnA.isPressed()) { M5.update(); delay(10); }
        }
    } else {
        if (started && millis() - downMs < 1500) {
            Serial.println("[System] Short press — continue");
            unsigned long elap = (millis() - detector.getSessionStartMs()) / 60000;
            display.showMonitoring(detector.getState(), elap, true, detector.getFallAsleepProgress(), wifi.isConnected());
            sysState = SYS_MONITORING;
        }
        started = false;
    }
}

void uploadSessionData() {
    String json = session.toJson();
    Serial.printf("[Upload] Queueing: %s\n", json.c_str());
    if (!wifi.isConnected()) {
        wifi.uploadData(json); // saves to offline queue, no blocking
    } else {
        wifi.uploadData(json); // tries upload, may take time
    }
}

void uploadDeferred() {
    // Non-blocking: just save to queue, upload later in wifi.loop()
    String json = session.toJson();
    Serial.printf("[Upload] Deferred queue\n");
    if (!wifi.isConnected()) {
        wifi.uploadData(json);
    }
}
