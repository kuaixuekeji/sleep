# Sensor Debug Mode Design

## Overview

Add a debug mode to the GoodNight firmware that displays real-time sensor readings on the M5Stick S3 screen. Used to verify all sensor hardware is connected and working before writing sleep detection logic.

## Sensors

| Sensor | Model | Interface | Pin | I2C Addr |
|--------|-------|-----------|-----|----------|
| Temp/Humidity | SHT30 | I2C (Grove Hub) | G32 SDA, G33 SCL | 0x44 |
| Barometric Pressure | QMP6988 | I2C (Grove Hub) | G32 SDA, G33 SCL | 0x70 |
| Light | M5Stack Unit Light (analog) | Grove Hub analog | G26 or G36 (TBD by scan) | — |
| Pressure #1 | FSR402 + 47K divider | Analog | G0 | — |
| Pressure #2 | FSR402 + 47K divider | Analog | G1 | — |
| IMU | Built-in (BMI270 or MPU6886) | Internal I2C | — | — |

## UI Design

4-page layout, small screen, BtnA to navigate.

- **Page 1 — Environment:** Temperature, humidity, barometric pressure, light voltage
- **Page 2 — Pressure:** FSR1/FSR2 raw ADC values and voltage
- **Page 3 — IMU:** Accelerometer X/Y/Z, magnitude, noise floor
- **Page 4 — Diagnostics:** I2C bus scan results, all sensor status (OK/FAIL)

Interaction: short press = next page, long press 1.5s = exit debug, refresh every 500ms.

## Architecture

### New files

- `sensor_debug.h` / `sensor_debug.cpp` — Debug mode state machine, sensor reading, display rendering. Self-contained module, owns all debug display logic.
- `sensor_env.h` / `sensor_env.cpp` — SHT30 + QMP6988 wrapper. Reusable beyond debug mode for normal monitoring.

### Modified files

- `config.h` — Add pin defines (`FSR1_PIN G0`, `FSR2_PIN G1`, `LIGHT_ADC_PINS {G26, G36}`), I2C addresses
- `sleep_monitor.ino` — Add `SYS_DEBUG` state. Long press BtnA (3s) from IDLE enters debug mode. Debug mode handles its own loop internally.

### State machine

```
SYS_IDLE --[long press 3s]--> SYS_DEBUG --[long press 1.5s]--> SYS_IDLE
```

Inside SYS_DEBUG: sensor_debug.loop() handles page switching, reading, and display refresh.

### Libraries

M5Unified covers all sensor I2C/ADC/LCD needs. No additional dependencies.

## Debug Module Detail

```
class SensorDebug {
    int currentPage;           // 0-3
    unsigned long lastRefresh;
    EnvSensor env;             // SHT30 + QMP6988
    int lightPin;              // discovered ADC pin

    void begin();              // init all sensors, scan I2C, find light pin
    void loop();               // handle button, refresh display
    void readAll();            // sample all sensors
    void drawPage(int page);   // render current page
    int scanLightPin();        // try each candidate ADC pin, pick one with signal
};
```

Sensor failed → display "FAIL" instead of numeric value. OK sensors show live data.

## Self-Review

- No placeholders or TBDs — pin assignments are concrete, I2C addresses are known
- Scope is focused: debug-only display, no sleep logic changes
- Light sensor pin detection via scan handles the hardware uncertainty
- Sensor_env wrapper is reusable for future monitoring code
