#ifndef CONFIG_H
#define CONFIG_H

// ---- WiFi ----
#define WIFI_SSID           "username"
#define WIFI_PASSWORD       "password"

// ---- Server ----
#define SERVER_URL          "http://127.0.0.1:8080/backend/api.php?action=upload"
#define UPLOAD_SECRET_KEY   "change-me-to-a-random-secret-key"

// ---- Device Identity ----
#define DEVICE_ID           "m5stick-s3-001"
#define FIRMWARE_VERSION    "1.0.0"

// ---- Sleep Detection Thresholds ----
#define SAMPLE_RATE_HZ          100
#define WINDOW_SIZE_SAMPLES     100       // 1 second at 100Hz
#define DELTA_THRESHOLD_DEEP    0.008f    // Below this = deep sleep (very still)
#define DELTA_THRESHOLD_LIGHT   0.04f     // Below this = light sleep, above = awake
#define LOWPASS_ALPHA           0.1f

// Hysteresis: sleep state transitions
#define DEEP_TO_LIGHT_WINDOWS   3
#define LIGHT_TO_DEEP_WINDOWS   3
#define LIGHT_TO_AWAKE_WINDOWS  2
#define AWAKE_TO_LIGHT_WINDOWS  5
#define FALLING_ASLEEP_WINDOWS  1200      // ~20 min at 1Hz

// ---- Session Triggers ----
#define WAKE_SUSTAINED_MINUTES  15
#define SLEEP_ONSET_STILL_MINUTES 5

// ---- White Noise ----
#define WHITE_NOISE_DEFAULT_MINUTES  30
#define WHITE_NOISE_MAX_MINUTES      60

// ---- BLE ----
#define XIAOMI_SWITCH_MAC       "AA:BB:CC:DD:EE:FF"

// ---- Data ----
#define MAX_OFFLINE_QUEUE   30
#define NVS_NAMESPACE       "sleep"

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

#endif
