#pragma once
#include <Arduino.h>
#include <Adafruit_SSD1306.h>

// ============================================================
//  Telas do OLED SSD1306
// ============================================================

extern Adafruit_SSD1306 display;

bool uiInit();
void uiMessage(const char* linha1, const char* linha2);
void uiConnecting(const char* ssid);
void uiPortal(const char* ap, const char* ip);
void uiConnected(const char* ip);
void uiMain(float db, bool wifiOk, uint16_t segundosEnvio, const char* status);
