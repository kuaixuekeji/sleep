#ifndef SENSOR_DEBUG_H
#define SENSOR_DEBUG_H
#include <Arduino.h>
#include "sensor_env.h"
#include "imu_sensor.h"

class SensorDebug {
public:
    bool begin();
    void loop();
    bool isExiting();
    IMUSensor* imuRef = nullptr;

private:
    int page = 0;
    unsigned long lastRefresh = 0;
    bool exitFlag = false;
    int lightPin = -1;

    EnvSensor env;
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
