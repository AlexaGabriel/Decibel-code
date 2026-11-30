#pragma once
#include "config.h"

// ============================================================
//  Ajustes persistidos na NVS (Preferences)
//  As credenciais de Wi-Fi ficam por conta do WiFiManager.
// ============================================================

struct Settings {
  char     siteUrl[128];   // ex.: http://192.168.0.10:8000 (vazio = nao envia)
  char     local[40];      // nome do ambiente no site
  float    calibOffset;    // offset de calibracao em dB
  uint8_t  ledBrightness;  // 0..255
  uint16_t periodSec;      // periodo de envio em segundos
};

extern Settings settings;

void settingsLoad();
void settingsSave();
void settingsSanitize();
