#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
class WiFiManager {
public:
    bool begin(); void loop();
    bool isConnected() const { return WiFi.status() == WL_CONNECTED; }
    bool uploadData(const String& json);
    void queueForLater(const String& json);  // non-blocking save to offline queue
    void processOfflineQueue();
    int getQueueSize();
private:
    bool connectWiFi();
    void saveToOfflineQueue(const String& json);
    bool sendPostRequest(const String& json);
};
#endif
