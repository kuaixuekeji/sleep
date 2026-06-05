#include "sensor_debug.h"
#include "config.h"
#include <M5Unified.h>

bool SensorDebug::begin() {
    Serial.println("[DEBUG] Sensor debug mode starting...");

    if (!env.begin()) {
        Serial.println("[DEBUG] WARNING: No env sensors found");
    }

    lightPin = scanLightPin();
    Serial.printf("[DEBUG] Light sensor on pin G%d\n", lightPin);
    if (lightPin >= 0) {
        pinMode(lightPin, INPUT);
    }

    page = 0;
    readAll();

    M5.Lcd.fillScreen(TFT_BLACK);
    drawEnvPage();
    lastRefresh = millis();
    exitFlag = false;

    return true;
}

int SensorDebug::scanLightPin() {
    int candidates[] = {LIGHT_ADC_PIN_A, LIGHT_ADC_PIN_B};
    for (int pin : candidates) {
        pinMode(pin, INPUT);
        delay(10);
        int val = analogRead(pin);
        Serial.printf("[DEBUG] Light scan G%d: ADC=%d\n", pin, val);
        if (val > 10 && val < 4080) {
            return pin;
        }
    }
    return LIGHT_ADC_PIN_A;
}

void SensorDebug::readAll() {
    envData = env.read();

    fsr1Raw = analogRead(FSR1_PIN);
    fsr2Raw = analogRead(FSR2_PIN);

    if (imuRef) {
        AccelData accel = imuRef->readAccel();
        ax = accel.ax;
        ay = accel.ay;
        az = accel.az;
        mag = accel.magnitude;
        noiseFloor = imuRef->getNoiseFloor();
    }
}

void SensorDebug::loop() {
    // NOTE: Do NOT call M5.update() here. Main loop calls it before entering
    // debug mode, and calling it again would consume button events.

    // G12 short press -> exit
    if (M5.BtnB.wasPressed()) {
        Serial.println("[DEBUG] G12 short press - exit debug mode");
        exitFlag = true;
        return;
    }

    // G11 short press -> next page
    if (M5.BtnA.wasPressed()) {
        page = (page + 1) % 4;
        Serial.printf("[DEBUG] Switch to page %d\n", page);
        M5.Lcd.fillScreen(TFT_BLACK);
        readAll();
        switch (page) {
            case 0: drawEnvPage(); break;
            case 1: drawPressurePage(); break;
            case 2: drawIMUPage(); break;
            case 3: drawDiagPage(); break;
        }
    }

    // Auto refresh
    if (millis() - lastRefresh >= DEBUG_REFRESH_MS) {
        lastRefresh = millis();
        readAll();

        switch (page) {
            case 0: drawEnvPage(); break;
            case 1: drawPressurePage(); break;
            case 2: drawIMUPage(); break;
            case 3: drawDiagPage(); break;
        }
    }
}

bool SensorDebug::isExiting() {
    return exitFlag;
}

void SensorDebug::drawEnvPage() {
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);

    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(2, 2);
    M5.Lcd.print("[ENV] P1/4");

    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(5, 25);
    if (envData.tempValid) {
        M5.Lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
        M5.Lcd.printf("T %.1fC", envData.temperature);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("T FAIL");
    }

    M5.Lcd.setCursor(5, 55);
    if (envData.humidValid) {
        M5.Lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
        M5.Lcd.printf("H %.1f%%", envData.humidity);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("H FAIL");
    }

    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(5, 90);
    if (envData.pressValid) {
        M5.Lcd.setTextColor(TFT_CYAN, TFT_BLACK);
        M5.Lcd.printf("Press %.1f hPa", envData.pressure);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("Press FAIL");
    }

    M5.Lcd.setCursor(5, 108);
    if (lightPin >= 0) {
        int lval = analogRead(lightPin);
        float lv = lval * 3.3f / 4095.0f;
        M5.Lcd.setTextColor(TFT_MAGENTA, TFT_BLACK);
        M5.Lcd.printf("Lgt ADC:%d %.2fV", lval, lv);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("Light FAIL");
    }
}

void SensorDebug::drawPressurePage() {
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(2, 2);
    M5.Lcd.print("[FSR] P2/4");

    bool fsr1ok = (fsr1Raw > 10 && fsr1Raw < 4080);
    bool fsr2ok = (fsr2Raw > 10 && fsr2Raw < 4080);

    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(5, 25);
    if (fsr1ok) {
        float v1 = fsr1Raw * 3.3f / 4095.0f;
        M5.Lcd.setTextColor(TFT_ORANGE, TFT_BLACK);
        M5.Lcd.printf("F1 ADC:%-4d", fsr1Raw);
        M5.Lcd.setCursor(5, 55);
        M5.Lcd.printf("   %.2fV", v1);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("F1 FAIL");
    }

    M5.Lcd.setCursor(5, 85);
    if (fsr2ok) {
        float v2 = fsr2Raw * 3.3f / 4095.0f;
        M5.Lcd.setTextColor(TFT_PINK, TFT_BLACK);
        M5.Lcd.printf("F2 ADC:%-4d", fsr2Raw);
        M5.Lcd.setCursor(5, 115);
        M5.Lcd.printf("   %.2fV", v2);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("F2 FAIL");
    }
}

void SensorDebug::drawIMUPage() {
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(2, 2);
    M5.Lcd.print("[IMU] P3/4");

    if (imuRef == nullptr || mag == 0) {
        M5.Lcd.setTextSize(2);
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.setCursor(60, 55);
        M5.Lcd.print("IMU FAIL");
        return;
    }

    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(5, 20);
    M5.Lcd.printf("Ax %+6.3f g", ax);
    M5.Lcd.setCursor(5, 38);
    M5.Lcd.printf("Ay %+6.3f g", ay);
    M5.Lcd.setCursor(5, 56);
    M5.Lcd.printf("Az %+6.3f g", az);

    M5.Lcd.setCursor(5, 78);
    M5.Lcd.setTextColor(TFT_GREEN, TFT_BLACK);
    M5.Lcd.printf("Mag %.4f g", mag);
    M5.Lcd.setCursor(5, 100);
    M5.Lcd.printf("Noise %.4f", noiseFloor);
}

void SensorDebug::drawDiagPage() {
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(2, 2);
    M5.Lcd.print("[DIAG] P4/4");

    int y = 20;
    M5.Lcd.setCursor(5, y);
    M5.Lcd.setTextColor(envData.tempValid ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("SHT30   %s", envData.tempValid ? "OK" : "FAIL");
    y += 16; M5.Lcd.setCursor(5, y);

    M5.Lcd.setTextColor(envData.pressValid ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("QMP6988 %s", envData.pressValid ? "OK" : "FAIL");
    y += 16; M5.Lcd.setCursor(5, y);

    bool lightOk = (lightPin >= 0) && (analogRead(lightPin) > 10);
    M5.Lcd.setTextColor(lightOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("Light   %s G%d", lightOk ? "OK" : "FAIL", lightPin);
    y += 16; M5.Lcd.setCursor(5, y);

    bool fsr1ok = (fsr1Raw > 10 && fsr1Raw < 4080);
    bool fsr2ok = (fsr2Raw > 10 && fsr2Raw < 4080);
    M5.Lcd.setTextColor(fsr1ok ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("FSR1 G0 %s ADC:%d", fsr1ok ? "OK" : "?", fsr1Raw);
    y += 16; M5.Lcd.setCursor(5, y);
    M5.Lcd.setTextColor(fsr2ok ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("FSR2 G1 %s ADC:%d", fsr2ok ? "OK" : "?", fsr2Raw);
    y += 16; M5.Lcd.setCursor(5, y);

    bool imuOk = (mag > 0.5f && mag < 1.5f);
    M5.Lcd.setTextColor(imuOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("IMU     %s", imuOk ? "OK" : "FAIL");
}
