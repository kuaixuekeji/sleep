#include "sleep_session.h"
#include "config.h"

void SleepSession::begin(const char* user) { strncpy(username, user, sizeof(username)-1); sessionStartMs = millis(); active = true; ended = false; sleepOnsetFired = false; }
void SleepSession::update(SleepState state) { if (!active || ended) return; if (!sleepOnsetFired && state == SLEEP_DEEP) { sleepOnsetFired = true; sleepTimeMs = millis(); } }
bool SleepSession::isSleepOnset() const { return sleepOnsetFired; }
void SleepSession::end() { if (!active || ended) return; wakeTimeMs = millis(); active = false; ended = true; }

SleepRecord SleepSession::getRecord() {
    SleepRecord rec; memset(&rec, 0, sizeof(rec));
    strncpy(rec.username, username, sizeof(rec.username)-1);
    getDateStr(rec.date, sizeof(rec.date));
    getTimeStr(rec.sleep_time, sizeof(rec.sleep_time), sleepOnsetFired ? sleepTimeMs : sessionStartMs);
    getTimeStr(rec.wake_time, sizeof(rec.wake_time), wakeTimeMs);
    if (sleepOnsetFired) rec.total_duration_minutes = (wakeTimeMs - sleepTimeMs) / 60000;
    else rec.total_duration_minutes = (wakeTimeMs - sessionStartMs) / 60000;
    rec.deep_duration_minutes = deepMs / 60000;
    rec.light_duration_minutes = lightMs / 60000;
    rec.awake_duration_minutes = awakeMs / 60000;
    rec.movement_count = movements;
    rec.score = calculateScore();
    strncpy(rec.score_tier, rec.score >= 85 ? "excellent" : rec.score >= 70 ? "good" : rec.score >= 60 ? "average" : "poor", sizeof(rec.score_tier)-1);
    rec.white_noise_used = noiseUsed;
    strncpy(rec.white_noise_type, noiseType, sizeof(rec.white_noise_type)-1);
    strncpy(rec.device_id, DEVICE_ID, sizeof(rec.device_id)-1);
    strncpy(rec.firmware_version, FIRMWARE_VERSION, sizeof(rec.firmware_version)-1);
    snprintf(rec.recorded_at, sizeof(rec.recorded_at), "%sT%s:00Z", rec.date, rec.wake_time);
    return rec;
}

String SleepSession::toJson() {
    SleepRecord r = getRecord();
    String j; j.reserve(512);
    j = "{\"username\":\"" + String(r.username) + "\",\"date\":\"" + String(r.date) + "\",";
    j += "\"sleep_time\":\"" + String(r.sleep_time) + "\",\"wake_time\":\"" + String(r.wake_time) + "\",";
    j += "\"total_duration_minutes\":" + String(r.total_duration_minutes) + ",";
    j += "\"deep_duration_minutes\":" + String(r.deep_duration_minutes) + ",";
    j += "\"light_duration_minutes\":" + String(r.light_duration_minutes) + ",";
    j += "\"awake_duration_minutes\":" + String(r.awake_duration_minutes) + ",";
    j += "\"movement_count\":" + String(r.movement_count) + ",\"score\":" + String(r.score) + ",";
    j += "\"score_tier\":\"" + String(r.score_tier) + "\",";
    j += "\"white_noise_used\":" + String(r.white_noise_used ? "true" : "false") + ",";
    j += "\"white_noise_type\":\"" + String(r.white_noise_type) + "\",";
    j += "\"device_id\":\"" + String(r.device_id) + "\",\"firmware_version\":\"" + String(r.firmware_version) + "\",";
    j += "\"recorded_at\":\"" + String(r.recorded_at) + "\"}";
    return j;
}

uint8_t SleepSession::calculateScore() {
    SleepRecord r = getRecord();
    if (r.total_duration_minutes == 0) return 0;
    float s = 100.0f;
    float ap = (float)r.awake_duration_minutes / r.total_duration_minutes * 100.0f;
    if (ap > 10.0f) s -= fminf((ap - 10.0f) * 2.0f, 30.0f);
    s -= fminf((float)r.movement_count, 20.0f);
    float th = r.total_duration_minutes / 60.0f;
    if (th < 6.0f) s -= (6.0f - th) * 5.0f;
    if (th > 10.0f) s -= (th - 10.0f) * 5.0f;
    float ef = (r.deep_duration_minutes + r.light_duration_minutes) / (float)r.total_duration_minutes * 100.0f;
    if (ef > 90.0f) s += 5.0f;
    if (ef < 80.0f) s -= 10.0f;
    s = constrain(s, 0, 100);
    return (uint8_t)roundf(s);
}

void SleepSession::getTimeStr(char* buf, size_t len, unsigned long ms) { unsigned long sec = ms/1000; snprintf(buf, len, "%02lu:%02lu", (sec/3600)%24, (sec%3600)/60); }
void SleepSession::getDateStr(char* buf, size_t len) { snprintf(buf, len, "2026-05-22"); }
