#ifndef STORAGE_H
#define STORAGE_H
#include <Arduino.h>
class Storage {
public:
    bool begin();
    String getUsername(); void setUsername(const String& u);
    String getBleMac(); void setBleMac(const String& m);
    uint16_t getNoiseDuration(); void setNoiseDuration(uint16_t m);
    bool isSpiffsReady() const { return spiffsReady; }
private:
    bool spiffsReady = false;
};
#endif
