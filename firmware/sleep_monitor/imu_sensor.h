#ifndef IMU_SENSOR_H
#define IMU_SENSOR_H
#include <Arduino.h>

struct AccelData { float ax, ay, az, magnitude; };

class IMUSensor {
public:
    bool begin();
    void calibrate();
    AccelData readAccel();
    float getNoiseFloor();
private:
    float noiseFloor = 0.02f;
    bool initialized = false;
    float rawToG(int16_t raw);
};
#endif
