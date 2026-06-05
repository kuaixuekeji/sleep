#include "sensor_env.h"
#include "config.h"

bool EnvSensor::begin() {
    // M5Unified already initializes Wire with correct pins
    delay(10);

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

    // Validate CRC: buf[2] = CRC(buf[0],buf[1]), buf[5] = CRC(buf[3],buf[4])
    if (crc8(buf, 2) != buf[2]) return false;
    if (crc8(&buf[3], 2) != buf[5]) return false;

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
        if (chipId != 0x5C) {
            Serial.printf("[QMP6988] Wrong chip ID, aborting\n");
            return false;
        }
    }

    // Read calibration coefficients (0xA0-0xB7, 24 bytes)
    uint8_t cal[24];
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xA0);
    Wire.endTransmission();
    Wire.requestFrom(QMP6988_ADDR, (uint8_t)24);
    for (int i = 0; i < 24; i++) cal[i] = (i < Wire.available()) ? Wire.read() : 0;

    a0   = ((uint16_t)cal[0] << 8)  | cal[1];
    b00  = ((uint16_t)cal[2] << 8)  | cal[3];
    a1   = ((uint16_t)cal[4] << 8)  | cal[5];
    b10  = ((uint16_t)cal[6] << 8)  | cal[7];
    a2   = ((uint16_t)cal[8] << 8)  | cal[9];
    b20  = ((uint16_t)cal[10] << 8) | cal[11];
    bpa1 = ((uint16_t)cal[12] << 8) | cal[13];
    bpa2 = ((uint16_t)cal[14] << 8) | cal[15];
    bpa3 = ((uint16_t)cal[16] << 8) | cal[17];
    bpat1= ((uint16_t)cal[18] << 8) | cal[19];
    bpat2= ((uint16_t)cal[20] << 8) | cal[21];
    bpat3= ((uint16_t)cal[22] << 8) | cal[23];

    // Configure 0xF4 (CTRLMEAS): power mode normal [1:0]=3, temp OS 8x [7:5]=4, press OS 8x [4:2]=4
    // Value: (4<<5) | (4<<2) | 0x03 = 0x80 | 0x10 | 0x03 = 0x93
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xF4);
    Wire.write(0x93);
    Wire.endTransmission();

    // Configure 0xF1 (CONFIG): IIR filter off
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xF1);
    Wire.write(0x00);
    Wire.endTransmission();

    return true;
}

bool EnvSensor::readQMP6988(float& pressure, float& temp) {
    if (!qmp6988Found) return false;

    // Read raw pressure (0xF7-0xF9) and temp (0xFA-0xFC)
    uint8_t raw[6];
    Wire.beginTransmission(QMP6988_ADDR);
    Wire.write(0xF7);
    Wire.endTransmission();
    Wire.requestFrom(QMP6988_ADDR, (uint8_t)6);
    for (int i = 0; i < 6; i++) raw[i] = (i < Wire.available()) ? Wire.read() : 0;

    int32_t rawPress = ((int32_t)raw[0] << 16) | ((int32_t)raw[1] << 8) | raw[2];
    int32_t rawTemp  = ((int32_t)raw[3] << 16) | ((int32_t)raw[4] << 8) | raw[5];

    // If raw values are all zero, sensor not responding
    if (rawPress == 0 && rawTemp == 0) return false;

    // Compensation from QMP6988 datasheet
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
