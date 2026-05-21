#include "imu_sensor.h"
#include "config.h"
#include <M5Unified.h>

bool IMUSensor::begin() {
    delay(100);
    float ax, ay, az;
    M5.Imu.getAccel(&ax, &ay, &az);
    if (ax == 0 && ay == 0 && az == 0) { M5.Imu.update(); M5.Imu.getAccel(&ax, &ay, &az); }
    Serial.printf("[IMU] Init: ax=%.3f ay=%.3f az=%.3f\n", ax, ay, az);
    initialized = true;
    calibrate();
    return true;
}

void IMUSensor::calibrate() {
    float sum = 0;
    for (int i = 0; i < 100; i++) {
        AccelData d = readAccel();
        sum += fabs(d.magnitude - 1.0f);
        delay(10);
    }
    noiseFloor = sum / 100.0f;
    if (noiseFloor < 0.01f) noiseFloor = 0.02f;
}

AccelData IMUSensor::readAccel() {
    AccelData data;
    float ax, ay, az;
    M5.Imu.getAccel(&ax, &ay, &az);
    if (ax == 0 && ay == 0 && az == 0) { M5.Imu.update(); M5.Imu.getAccel(&ax, &ay, &az); }
    data.ax = ax; data.ay = ay; data.az = az;
    data.magnitude = sqrtf(ax * ax + ay * ay + az * az);
    return data;
}

float IMUSensor::getNoiseFloor() { return noiseFloor; }
float IMUSensor::rawToG(int16_t raw) { return (float)raw / 16384.0f; }
