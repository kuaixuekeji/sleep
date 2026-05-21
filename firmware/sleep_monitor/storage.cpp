#include "storage.h"
#include "config.h"
#include <Preferences.h>
#include <SPIFFS.h>

bool Storage::begin() { spiffsReady = SPIFFS.begin(true); return true; }
String Storage::getUsername() { Preferences p; p.begin(NVS_NAMESPACE, true); String u = p.getString("username", "admin"); p.end(); return u; }
void Storage::setUsername(const String& u) { Preferences p; p.begin(NVS_NAMESPACE, false); p.putString("username", u); p.end(); }
String Storage::getBleMac() { Preferences p; p.begin(NVS_NAMESPACE, true); String m = p.getString("ble_mac", ""); p.end(); return m; }
void Storage::setBleMac(const String& m) { Preferences p; p.begin(NVS_NAMESPACE, false); p.putString("ble_mac", m); p.end(); }
uint16_t Storage::getNoiseDuration() { Preferences p; p.begin(NVS_NAMESPACE, true); uint16_t d = p.getUShort("ns_dur", WHITE_NOISE_DEFAULT_MINUTES); p.end(); return d; }
void Storage::setNoiseDuration(uint16_t m) { Preferences p; p.begin(NVS_NAMESPACE, false); p.putUShort("ns_dur", m); p.end(); }
