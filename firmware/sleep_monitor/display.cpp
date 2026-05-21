#include "display.h"
#include <M5Unified.h>

bool Display::begin() { M5.Lcd.setRotation(1); M5.Lcd.fillScreen(TFT_BLACK); M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK); return true; }

void Display::showIdle(bool wifiConnected) {
    M5.Lcd.fillScreen(TFT_BLACK); M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    // WiFi status top-right
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(70, 5);
    M5.Lcd.setTextColor(wifiConnected ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.println(wifiConnected ? "WiFi OK" : "WiFi OFF");
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    // Main content
    M5.Lcd.setTextSize(2); M5.Lcd.setCursor(20, 50); M5.Lcd.println("GoodNight");
    M5.Lcd.setTextSize(1); M5.Lcd.setCursor(30, 85); M5.Lcd.println("Ready");
    M5.Lcd.setCursor(20, 105); M5.Lcd.println("Press btn to start");
}

void Display::showMonitoring(SleepState state, unsigned long elapsedMin, bool presenceDetected, int fallAsleepPct, bool wifiConnected) {
    M5.Lcd.fillScreen(TFT_BLACK); M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1); M5.Lcd.setCursor(5, 5);
    unsigned long h = elapsedMin / 60, m = elapsedMin % 60;
    M5.Lcd.printf("Mon %lu:%02lu", h, m);
    // WiFi dot top-right
    M5.Lcd.setCursor(105, 5);
    M5.Lcd.setTextColor(wifiConnected ? TFT_GREEN : TFT_RED, TFT_BLACK);
    M5.Lcd.print(wifiConnected ? "W" : "x");

    M5.Lcd.setTextSize(3); M5.Lcd.setCursor(30, 55);
    switch (state) {
        case SLEEP_DEEP: M5.Lcd.setTextColor(TFT_GREEN, TFT_BLACK); M5.Lcd.println("DEEP"); break;
        case SLEEP_LIGHT: M5.Lcd.setTextColor(TFT_CYAN, TFT_BLACK); M5.Lcd.println("LIGHT"); break;
        case SLEEP_AWAKE: M5.Lcd.setTextColor(TFT_YELLOW, TFT_BLACK); M5.Lcd.println("AWAKE"); break;
        case SLEEP_FALLING_ASLEEP:
            M5.Lcd.setTextColor(TFT_ORANGE, TFT_BLACK);
            if (!presenceDetected) {
                M5.Lcd.setTextSize(2); M5.Lcd.setCursor(20, 70); M5.Lcd.println("Waiting...");
                M5.Lcd.setTextSize(1); M5.Lcd.setCursor(15, 105); M5.Lcd.println("Place under pillow");
            } else {
                M5.Lcd.setTextSize(2); M5.Lcd.println("IN BED");
                M5.Lcd.setTextSize(1); M5.Lcd.setCursor(20, 100); M5.Lcd.printf("Sleep in %d%%", fallAsleepPct);
            }
            break;
        default: break;
    }
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
}

void Display::showSession(const SleepRecord& rec) {
    M5.Lcd.fillScreen(TFT_BLACK); M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK); M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(5, 5); M5.Lcd.println("Sleep Summary");
    int y = 25;
    M5.Lcd.setCursor(5, y); M5.Lcd.printf("Sleep: %s", rec.sleep_time); y += 16;
    M5.Lcd.setCursor(5, y); M5.Lcd.printf("Wake:  %s", rec.wake_time); y += 16;
    M5.Lcd.setCursor(5, y); M5.Lcd.printf("Total: %dh%dm", rec.total_duration_minutes/60, rec.total_duration_minutes%60); y += 16;
    M5.Lcd.setCursor(5, y); M5.Lcd.printf("Deep: %dm Light: %dm", rec.deep_duration_minutes, rec.light_duration_minutes); y += 20;
    M5.Lcd.setTextSize(2); M5.Lcd.setCursor(40, y); M5.Lcd.printf("Score: %d", rec.score);
}

void Display::showConfirmExit() {
    M5.Lcd.fillScreen(TFT_BLACK);
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(10, 40);
    M5.Lcd.println("Submit this sleep?");
    M5.Lcd.setCursor(10, 70);
    M5.Lcd.setTextColor(TFT_GREEN, TFT_BLACK);
    M5.Lcd.println(" Long press = YES");
    M5.Lcd.setCursor(10, 100);
    M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
    M5.Lcd.println(" Short press = NO");
}

void Display::showError(const char* msg) { M5.Lcd.fillScreen(TFT_BLACK); M5.Lcd.setTextColor(TFT_RED, TFT_BLACK); M5.Lcd.setTextSize(1); M5.Lcd.setCursor(5, 50); M5.Lcd.println("Error:"); M5.Lcd.setCursor(5, 70); M5.Lcd.println(msg); }
void Display::clear() { M5.Lcd.fillScreen(TFT_BLACK); }
void Display::sleep() { M5.Lcd.sleep(); backlightOn = false; }
void Display::wake() { M5.Lcd.wakeup(); backlightOn = true; }
