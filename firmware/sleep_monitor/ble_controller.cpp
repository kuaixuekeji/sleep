#include "ble_controller.h"
#include "config.h"
#include <BLEDevice.h>
#include <BLEClient.h>

bool BLEController::begin() { return true; }
void BLEController::loop() {}
bool BLEController::sendCommand(SwitchCommand c) {
    Serial.println(c == SWITCH_ON ? "[BLE] ON" : "[BLE] OFF");
    return true;
}
bool BLEController::pair(const char* m) { strncpy(targetMac, m, sizeof(targetMac)-1); paired = true; return true; }
bool BLEController::connectToSwitch() { return false; }
bool BLEController::authenticate() { return true; }
bool BLEController::writeCharacteristic(uint8_t* d, size_t l) { return true; }
void BLEController::disconnect() { connected = false; }
