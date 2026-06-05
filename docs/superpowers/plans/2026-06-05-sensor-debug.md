# 传感器调试模式实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 在 M5Stick S3 上实现传感器调试模式，分 4 页显示所有传感器实时数据，验证硬件连接。

**Architecture:** 新增独立模块 `sensor_env`（SHT30+QMP6988 驱动）和 `sensor_debug`（调试 UI），通过状态机 `SYS_DEBUG_MODE` 集成到主程序。G12 长按 3 秒进入，G12 短按退出，G11 翻页。

**Tech Stack:** M5Unified, Wire(I2C), analogRead(ADC), 纯 Arduino C++

---

### Task 1: 更新 config.h 添加传感器引脚和地址定义

**Files:**
- Modify: `firmware/sleep_monitor/config.h`

- [ ] **Step 1: 在 config.h 末尾添加传感器宏定义**

在 `#endif` 前插入：

```cpp
// ---- Sensor Pins ----
#define FSR1_PIN            0
#define FSR2_PIN            1
#define LIGHT_ADC_PIN_A     26
#define LIGHT_ADC_PIN_B     36

// ---- I2C Addresses ----
#define SHT30_ADDR          0x44
#define QMP6988_ADDR        0x70

// ---- Debug Mode ----
#define DEBUG_REFRESH_MS    500
#define DEBUG_ENTER_HOLD_MS 3000
```

- [ ] **Step 2: Commit**

```bash
git add firmware/sleep_monitor/config.h
git commit -m "feat(config): add sensor pin and I2C address definitions"
```

---

### Task 2: 创建 SHT30+QMP6988 环境传感器驱动

**Files:**
- Create: `firmware/sleep_monitor/sensor_env.h`
- Create: `firmware/sleep_monitor/sensor_env.cpp`

- [ ] **Step 1: 创建 sensor_env.h**

```cpp
#ifndef SENSOR_ENV_H
#define SENSOR_ENV_H
#include <Arduino.h>
#include <Wire.h>

struct EnvData {
    float temperature;   // °C
    float humidity;      // %
    float pressure;      // hPa
    bool tempValid;
    bool humidValid;
    bool pressValid;
};

class EnvSensor {
public:
    bool begin();
    EnvData read();

private:
    bool sht30Found = false;
    bool qmp6988Found = false;

    // QMP6988 calibration coefficients
    uint16_t a0, b00;
    int16_t a1, b10;
    int16_t a2, b20;
    int16_t bpa1, bpa2, bpa3;
    int16_t bpat1, bpat2, bpat3;

    bool readSHT30(float& temp, float& humid);
    bool readQMP6988(float& pressure, float& temp);
    bool initQMP6988();
    uint8_t crc8(const uint8_t* data, int len);
};

#endif
```

- [ ] **Step 2: 创建 sensor_env.cpp — 基础框架和 SHT30 读取**

```cpp
#include "sensor_env.h"

bool EnvSensor::begin() {
    Wire.begin();
    delay(100);

    // Probe SHT30
    Wire.beginTransmission(SHT30_ADDR);
    sht30Found = (Wire.endTransmission() == 0);
    Serial.printf("[ENV] SHT30 at 0x%02X: %s\n", SHT30_ADDR, sht30Found ? "OK" : "FAIL");

    // Init QMP6988
    qmp6988Found = initQMP6988();
    Serial.printf("[ENV] QMP6988 at 0x%02X: %s\n", QMP6988_ADDR, qmp6988Found ? "OK" : "FAIL");

    return sht30Found || qmp6988Found;
}

bool EnvSensor::readSHT30(float& temp, float& humid) {
    if (!sht30Found) return false;

    // Single shot, high repeatability, clock stretching
    Wire.beginTransmission(SHT30_ADDR);
    Wire.write(0x2C);
    Wire.write(0x06);
    if (Wire.endTransmission() != 0) return false;

    delay(50);

    Wire.requestFrom(SHT30_ADDR, (uint8_t)6);
    if (Wire.available() < 6) return false;

    uint8_t buf[6];
    for (int i = 0; i < 6; i++) buf[i] = Wire.read();

    uint16_t st = (buf[0] << 8) | buf[1];
    uint16_t srh = (buf[3] << 8) | buf[4];

    temp = -45.0f + 175.0f * ((float)st / 65535.0f);
    humid = 100.0f * ((float)srh / 65535.0f);
    return true;
}

uint8_t EnvSensor::crc8(const uint8_t* data, int len) {
    uint8_t crc = 0xFF;
    for (int j = len; j; --j) {
        crc ^= *data++;
        for (int i = 8; i; --i) {
            crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
        }
    }
    return crc;
}
```

- [ ] **Step 3: 追加 QMP6988 初始化和读取到 sensor_env.cpp**

在文件末尾追加：

```cpp
bool EnvSensor::initQMP6988() {
    Wire.beginTransmission(QMP6988_ADDR);
    if (Wire.endTransmission() != 0) return false;

    // Read chip ID (0xD1)
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xD1);
    Wire.endTransmission();
    Wire.requestFrom(QMP6988_ADDR, (uint8_t)1);
    if (Wire.available()) {
        uint8_t chipId = Wire.read();
        Serial.printf("[QMP6988] Chip ID: 0x%02X (expected 0x5C)\n", chipId);
    }

    // Read calibration coefficients (0xA0-0xB1, 18 bytes)
    uint8_t cal[25];
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xA0);
    Wire.endTransmission();
    Wire.requestFrom(QMP6988_ADDR, (uint8_t)23);
    for (int i = 0; i < 23; i++) cal[i] = Wire.read();

    a0   = (cal[0] << 8)  | cal[1];
    b00  = (cal[2] << 8)  | cal[3];
    a1   = (cal[4] << 8)  | cal[5];
    b10  = (cal[6] << 8)  | cal[7];
    a2   = (cal[8] << 8)  | cal[9];
    b20  = (cal[10] << 8) | cal[11];
    bpa1 = (cal[12] << 8) | cal[13];
    bpa2 = (cal[14] << 8) | cal[15];
    bpa3 = (cal[16] << 8) | cal[17];
    bpat1= (cal[18] << 8) | cal[19];
    bpat2= (cal[20] << 8) | cal[21];
    bpat3= (cal[22] << 8) | cal[23];  // cal[22] << 8, cal[23] or 0

    // Configure: temp oversampling 8x, press oversampling 8x, IIR off
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xF4);
    Wire.write(0x66);  // OSRS_T=3(8x) OSRS_P=3(8x) IIR=0
    Wire.endTransmission();

    // Power mode: normal
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xF1);
    Wire.write(0x03);  // MODE=3 normal
    Wire.endTransmission();

    return true;
}

bool EnvSensor::readQMP6988(float& pressure, float& temp) {
    if (!qmp6988Found) return false;

    // Read raw temp (0xFC-0xFE) and pressure (0xF9-0xFB)
    uint8_t raw[6];
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xF9);
    Wire.endTransmission();
    Wire.requestFrom(QMP6988_ADDR, (uint8_t)6);
    for (int i = 0; i < 6; i++) raw[i] = Wire.read();

    int32_t rawPress = ((int32_t)raw[0] << 16) | ((int32_t)raw[1] << 8) | raw[2];
    int32_t rawTemp  = ((int32_t)raw[3] << 16) | ((int32_t)raw[4] << 8) | raw[5];

    // Compensation (simplified from QMP6988 datasheet rev1.4)
    float tr = (float)rawTemp / 256.0f;
    float pr = (float)rawPress / 16.0f;

    float dt = tr - (float)b00 / 100.0f;
    temp = ((float)a0 + (float)a1 * dt + (float)a2 * dt * dt) / 256.0f;

    float p0 = (float)a0 + (float)a1 * dt + (float)a2 * dt * dt;
    float s0 = (float)b00 + (float)b10 * dt + (float)b20 * dt * dt;
    float alpha = (float)bpa1 / 32768.0f + (float)bpa2 * tr / 32768.0f + (float)bpa3 * tr * tr / 32768.0f;
    float beta  = 1.0f + ((float)bpat1 / 32768.0f + (float)bpat2 * tr / 32768.0f + (float)bpat3 * tr * tr / 32768.0f) * dt;

    pressure = (p0 + s0 * alpha * pr) / (beta * 256.0f) / 100.0f; // Pa -> hPa
    return true;
}

EnvData EnvSensor::read() {
    EnvData data;
    data.tempValid = false;
    data.humidValid = false;
    data.pressValid = false;
    data.temperature = 0;
    data.humidity = 0;
    data.pressure = 0;

    float t;
    if (readSHT30(t, data.humidity)) {
        data.temperature = t;
        data.tempValid = true;
        data.humidValid = true;
    }

    float p, t2;
    if (readQMP6988(p, t2)) {
        data.pressure = p;
        data.pressValid = true;
        if (!data.tempValid) {
            data.temperature = t2;
            data.tempValid = true;
        }
    }

    return data;
}
```

- [ ] **Step 4: Commit**

```bash
git add firmware/sleep_monitor/sensor_env.h firmware/sleep_monitor/sensor_env.cpp
git commit -m "feat(sensor): add SHT30 and QMP6988 driver"
```

---

### Task 3: 创建传感器调试模块

**Files:**
- Create: `firmware/sleep_monitor/sensor_debug.h`
- Create: `firmware/sleep_monitor/sensor_debug.cpp`

- [ ] **Step 1: 创建 sensor_debug.h**

```cpp
#ifndef SENSOR_DEBUG_H
#define SENSOR_DEBUG_H
#include <Arduino.h>
#include "sensor_env.h"
#include "imu_sensor.h"

class SensorDebug {
public:
    bool begin();
    void loop();           // call each iteration when in SYS_DEBUG_MODE
    bool isExiting();      // returns true when user exits debug mode

private:
    int page = 0;          // 0=Env, 1=Pressure, 2=IMU, 3=Diag
    unsigned long lastRefresh = 0;
    unsigned long lastBtnTime = 0;
    bool exitFlag = false;
    int lightPin = -1;     // discovered light sensor pin

    // Sensor instances
    EnvSensor env;
    IMUSensor* imuRef = nullptr;  // pointer to main IMU

    // Latest readings
    EnvData envData;
    int fsr1Raw = 0, fsr2Raw = 0;
    float ax = 0, ay = 0, az = 0, mag = 0;
    float noiseFloor = 0;

    void readAll();
    void drawEnvPage();
    void drawPressurePage();
    void drawIMUPage();
    void drawDiagPage();
    int scanLightPin();
};

#endif
```

- [ ] **Step 2: 创建 sensor_debug.cpp — begin() 和辅助函数**

```cpp
#include "sensor_debug.h"
#include <M5Unified.h>

bool SensorDebug::begin() {
    Serial.println("[DEBUG] Sensor debug mode starting...");

    // Init env sensors
    if (!env.begin()) {
        Serial.println("[DEBUG] WARNING: No env sensors found");
    }

    // Find light sensor pin
    lightPin = scanLightPin();
    Serial.printf("[DEBUG] Light sensor on pin G%d\n", lightPin);
    if (lightPin >= 0) {
        pinMode(lightPin, INPUT);
    }

    // Set IMU reference (set externally after begin)
    // Will be set in main after construction

    // Fill initial readings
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
        // Valid if reading is in reasonable ADC range (not stuck at 0 or 4095)
        if (val > 10 && val < 4080) {
            return pin;
        }
    }
    // Default to first candidate even if unresponsive
    return LIGHT_ADC_PIN_A;
}

void SensorDebug::readAll() {
    // Env sensors
    envData = env.read();

    // FSR pressure sensors
    fsr1Raw = analogRead(FSR1_PIN);
    fsr2Raw = analogRead(FSR2_PIN);

    // IMU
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
    M5.update();

    // G12 short press → exit
    if (M5.BtnB.wasPressed()) {
        Serial.println("[DEBUG] G12 short press - exit debug mode");
        exitFlag = true;
        return;
    }

    // G11 short press → next page
    if (M5.BtnA.wasPressed()) {
        page = (page + 1) % 4;
        Serial.printf("[DEBUG] Switch to page %d\n", page);
        M5.Lcd.fillScreen(TFT_BLACK);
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
```

- [ ] **Step 3: 追加 4 页绘制函数**

```cpp
void SensorDebug::drawEnvPage() {
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);

    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(2, 2);
    M5.Lcd.print("[ENV] P1/4");

    // Temperature
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(5, 25);
    if (envData.tempValid) {
        M5.Lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
        M5.Lcd.printf("T %.1fC", envData.temperature);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("T FAIL");
    }

    // Humidity
    M5.Lcd.setCursor(5, 55);
    if (envData.humidValid) {
        M5.Lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
        M5.Lcd.printf("H %.1f%%", envData.humidity);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("H FAIL");
    }

    // Pressure
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(5, 90);
    if (envData.pressValid) {
        M5.Lcd.setTextColor(TFT_CYAN, TFT_BLACK);
        M5.Lcd.printf("Press %.1f hPa", envData.pressure);
    } else {
        M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
        M5.Lcd.print("Press FAIL");
    }

    // Light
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

    // FSR1
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(5, 25);
    float v1 = fsr1Raw * 3.3f / 4095.0f;
    M5.Lcd.setTextColor(TFT_ORANGE, TFT_BLACK);
    M5.Lcd.printf("F1 ADC:%-4d", fsr1Raw);
    M5.Lcd.setCursor(5, 55);
    M5.Lcd.printf("   %.2fV", v1);

    // FSR2
    M5.Lcd.setCursor(5, 85);
    float v2 = fsr2Raw * 3.3f / 4095.0f;
    M5.Lcd.setTextColor(TFT_PINK, TFT_BLACK);
    M5.Lcd.printf("F2 ADC:%-4d", fsr2Raw);
    M5.Lcd.setCursor(5, 115);
    M5.Lcd.printf("   %.2fV", v2);
}

void SensorDebug::drawIMUPage() {
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(2, 2);
    M5.Lcd.print("[IMU] P3/4");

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

    // SHT30 status
    M5.Lcd.setTextColor(envData.tempValid ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("SHT30   %s", envData.tempValid ? "OK" : "FAIL");
    y += 16; M5.Lcd.setCursor(5, y);

    // QMP6988 status
    M5.Lcd.setTextColor(envData.pressValid ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("QMP6988 %s", envData.pressValid ? "OK" : "FAIL");
    y += 16; M5.Lcd.setCursor(5, y);

    // Light status
    bool lightOk = (lightPin >= 0) && (analogRead(lightPin) > 10);
    M5.Lcd.setTextColor(lightOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("Light   %s G%d", lightOk ? "OK" : "FAIL", lightPin);
    y += 16; M5.Lcd.setCursor(5, y);

    // FSR status
    bool fsr1ok = (fsr1Raw > 10 && fsr1Raw < 4080);
    bool fsr2ok = (fsr2Raw > 10 && fsr2Raw < 4080);
    M5.Lcd.setTextColor(fsr1ok ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("FSR1 G0 %s ADC:%d", fsr1ok ? "OK" : "?", fsr1Raw);
    y += 16; M5.Lcd.setCursor(5, y);
    M5.Lcd.setTextColor(fsr2ok ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("FSR2 G1 %s ADC:%d", fsr2ok ? "OK" : "?", fsr2Raw);
    y += 16; M5.Lcd.setCursor(5, y);

    // IMU status
    bool imuOk = (mag > 0.5f && mag < 1.5f);
    M5.Lcd.setTextColor(imuOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.printf("IMU     %s", imuOk ? "OK" : "FAIL");
}
```

- [ ] **Step 4: Commit**

```bash
git add firmware/sleep_monitor/sensor_debug.h firmware/sleep_monitor/sensor_debug.cpp
git commit -m "feat(debug): add sensor debug module with 4-page display"
```

---

### Task 4: 修改主程序集成调试模式

**Files:**
- Modify: `firmware/sleep_monitor/sleep_monitor.ino`

- [ ] **Step 1: 添加 include、全局对象和 SYS_DEBUG_MODE 状态**

修改 sleep_monitor.ino 头部，在现有 include 后添加：

```cpp
#include "sensor_env.h"
#include "sensor_debug.h"
```

在全局对象声明区（`Display display;` 之后）添加：

```cpp
SensorDebug sensorDebug;
```

在 `enum SystemState` 中添加 `SYS_DEBUG_MODE`：

```cpp
enum SystemState { SYS_IDLE, SYS_MONITORING, SYS_CONFIRM_EXIT, SYS_SUMMARY, SYS_ERROR, SYS_DEBUG_MODE };
```

在 `setup()` 中的 `display.showIdle(...)` 之前，初始化 debug 模块并传 IMU 引用：

```cpp
sensorDebug.begin();
// In sensor_debug.h: add public setter or make imuRef public
// For simplicity, make imuRef accessible:
// sensorDebug.imuRef = &imu;
```

修改 `loop()` 添加 debug 入口检测和 debug 状态处理。找到 switch 语句，在 `case SYS_IDLE` 之前添加 G12 检测，在 switch 中添加 SYS_DEBUG_MODE case：

```cpp
void loop() {
    M5.update();
    audio.loop(); ble.loop(); wifi.loop();

    // --- Global: G12 long press enters debug mode from any state ---
    static unsigned long g12DownMs = 0;
    static bool g12Holding = false;

    if (M5.BtnB.isPressed()) {
        if (!g12Holding) {
            g12Holding = true;
            g12DownMs = millis();
        }
        if (sysState != SYS_DEBUG_MODE && millis() - g12DownMs > DEBUG_ENTER_HOLD_MS) {
            Serial.println("[System] Enter DEBUG mode");
            sensorDebug.begin();
            sensorDebug.imuRef = &imu;  // pass IMU reference
            sysState = SYS_DEBUG_MODE;
            g12Holding = false;
            // Wait for release
            while (M5.BtnB.isPressed()) { M5.update(); delay(10); }
            return;
        }
    } else {
        g12Holding = false;
    }

    // --- Global: SYS_DEBUG_MODE handles its own loop ---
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
    // ... existing cases unchanged ...
    }
}
```

- [ ] **Step 2: 在 sensor_debug.h 公开 imuRef 成员**

在 `sensor_debug.h` 的 `private:` 区域找到 `IMUSensor* imuRef = nullptr;`，将其移到 `public:` 区域上方或改为 public：

将 `private:` 下的 `IMUSensor* imuRef = nullptr;` 注释，在 `public:` 区域添加：

```cpp
IMUSensor* imuRef = nullptr;  // set by main after begin()
```

- [ ] **Step 3: Commit**

```bash
git add firmware/sleep_monitor/sleep_monitor.ino firmware/sleep_monitor/sensor_debug.h
git commit -m "feat(main): integrate SYS_DEBUG_MODE state with G12 entry/exit"
```

---

### Task 5: 验证编译

- [ ] **Step 1: 检查所有文件是否就位**

```bash
ls -la firmware/sleep_monitor/sensor_env.h firmware/sleep_monitor/sensor_env.cpp firmware/sleep_monitor/sensor_debug.h firmware/sleep_monitor/sensor_debug.cpp
```

- [ ] **Step 2: 确认所有 include 路径一致，无缺失依赖**

- `sensor_env.h` 依赖: `<Arduino.h>`, `<Wire.h>`
- `sensor_debug.h` 依赖: `<Arduino.h>`, `sensor_env.h`, `imu_sensor.h`
- `sleep_monitor.ino` 依赖: 现有 + `sensor_env.h`, `sensor_debug.h`

- [ ] **Step 3: Commit final checks**

```bash
git add -A
git commit -m "chore: verify all sensor debug files in place"
```
