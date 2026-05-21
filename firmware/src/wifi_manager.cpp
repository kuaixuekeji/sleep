#include "wifi_manager.h"
#include "config.h"
#include <Preferences.h>

bool WiFiManager::begin() { WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); return connectWiFi(); }

bool WiFiManager::connectWiFi() {
    if (WiFi.status() == WL_CONNECTED) return true;
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    unsigned long s = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - s < 10000) delay(500);
    if (WiFi.status() == WL_CONNECTED) { Serial.printf("[WiFi] OK %s\n", WiFi.localIP().toString().c_str()); return true; }
    Serial.println("[WiFi] FAIL");
    return false;
}

void WiFiManager::loop() {
    if (!isConnected()) { static unsigned long lr; if (millis()-lr > 30000) { lr=millis(); connectWiFi(); } }
    if (isConnected()) processOfflineQueue();
}

void WiFiManager::queueForLater(const String& json) {
    saveToOfflineQueue(json);
    Serial.printf("[WiFi] Queued (%d in queue)\n", getQueueSize());
}

bool WiFiManager::uploadData(const String& json) {
    if (!isConnected() && !connectWiFi()) { saveToOfflineQueue(json); return false; }
    if (sendPostRequest(json)) return true;
    saveToOfflineQueue(json); return false;
}

bool WiFiManager::sendPostRequest(const String& json) {
    HTTPClient h; h.begin(SERVER_URL);
    h.addHeader("Content-Type", "application/json");
    h.addHeader("Authorization", "Bearer " + String(UPLOAD_SECRET_KEY));
    h.setTimeout(10000);
    int c = h.POST(json);
    if (c == 200) { Serial.println("[WiFi] Upload OK"); h.end(); return true; }
    Serial.printf("[WiFi] Upload HTTP %d\n", c); h.end(); return false;
}

void WiFiManager::saveToOfflineQueue(const String& json) {
    Preferences p; p.begin(NVS_NAMESPACE, false);
    int n = p.getInt("qcnt", 0);
    if (n >= MAX_OFFLINE_QUEUE) {
        for (int i = 1; i < MAX_OFFLINE_QUEUE; i++) p.putString(("q"+String(i-1)).c_str(), p.getString(("q"+String(i)).c_str(), ""));
        n = MAX_OFFLINE_QUEUE - 1;
    }
    p.putString(("q"+String(n)).c_str(), json); p.putInt("qcnt", n+1); p.end();
}

void WiFiManager::processOfflineQueue() {
    Preferences p; p.begin(NVS_NAMESPACE, false);
    int n = p.getInt("qcnt", 0); if (n == 0) { p.end(); return; }
    int sc = 0;
    for (int i = 0; i < n; i++) {
        String j = p.getString(("q"+String(i)).c_str(), "");
        if (j.length() > 0 && sendPostRequest(j)) { p.remove(("q"+String(i)).c_str()); sc++; } else break;
    }
    if (sc > 0) {
        int ni = 0;
        for (int i = 0; i < n; i++) { String j = p.getString(("q"+String(i)).c_str(), ""); if (j.length() > 0) { if (ni != i) { p.putString(("q"+String(ni)).c_str(), j); p.remove(("q"+String(i)).c_str()); } ni++; } }
        p.putInt("qcnt", ni);
    }
    p.end();
}

int WiFiManager::getQueueSize() { Preferences p; p.begin(NVS_NAMESPACE, true); int n = p.getInt("qcnt", 0); p.end(); return n; }
