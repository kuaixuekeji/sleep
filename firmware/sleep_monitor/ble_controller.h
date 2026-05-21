#ifndef BLE_CONTROLLER_H
#define BLE_CONTROLLER_H
#include <Arduino.h>
enum SwitchCommand { SWITCH_OFF, SWITCH_ON, SWITCH_NIGHT_LIGHT_ON, SWITCH_NIGHT_LIGHT_OFF };
class BLEController {
public:
    bool begin(); void loop();
    bool sendCommand(SwitchCommand cmd);
    bool pair(const char* mac);
    bool isConnected() const { return connected; }
    bool isPaired() const { return paired; }
private:
    bool connected = false, paired = false;
    char targetMac[18] = {0};
    bool connectToSwitch();
    bool authenticate();
    bool writeCharacteristic(uint8_t* data, size_t len);
    void disconnect();
};
#endif
