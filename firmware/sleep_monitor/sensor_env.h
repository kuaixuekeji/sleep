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
