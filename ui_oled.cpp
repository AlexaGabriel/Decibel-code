#include "ui_oled.h"
#include "config.h"
#include "audio_db.h"
#include <Wire.h>
#include <math.h>
#include <string.h>

static bool     gOk = false;
static uint32_t gHoldUntil = 0;

static void centro(const char* txt, int16_t y, uint8_t size) {
  if (!txt) return;
  int16_t w = (int16_t)strlen(txt) * 6 * size;
  int16_t x = (SCREEN_WIDTH - w) / 2;
  if (x < 0) x = 0;
  display.setTextSize(size);
  display.setCursor(x, y);
  display.print(txt);
}

static void limpar() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
}

bool uiInit() {
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("[oled] 400kHz falhou, tentando 100kHz..."));
    Wire.end();
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(100000);
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
      Serial.println(F("[oled] display nao encontrado"));
      gOk = false;
      return false;
    }
  }

  gOk = true;
  display.setTextColor(SSD1306_WHITE);
  limpar();
  centro("DECIBEL", 18, 2);
  centro("MONITOR", 36, 1);
  centro("v" FW_VERSION, 50, 1);
  display.display();
  return true;
}

void uiMessage(const char* linha1, const char* linha2) {
  if (!gOk) return;
  gHoldUntil = 0;
  limpar();
  centro(linha1, 22, 1);
  if (linha2) centro(linha2, 38, 1);
  display.display();
}

void uiConnecting(const char* ssid) {
  if (!gOk) return;
  gHoldUntil = 0;
  limpar();
  centro("CONECTANDO", 14, 1);

  char rede[24];
  snprintf(rede, sizeof(rede), "%.20s", ssid ? ssid : "");
  centro(rede, 30, 1);
  centro("aguarde...", 46, 1);
  display.display();
}

void uiPortal(const char* ap, const char* ip) {
  if (!gOk) return;
  gHoldUntil = 0;
  limpar();
  centro("MODO WI-FI", 4, 1);
  centro("Conecte no celular", 18, 1);
  centro(ap, 30, 1);
  centro("Abra no navegador:", 44, 1);
  centro(ip, 54, 1);
  display.display();
}

void uiConnected(const char* ip) {
  if (!gOk) return;
  limpar();
  centro("WIFI CONECTADO", 12, 1);
  centro(ip, 30, 1);
  centro("decibel.local", 46, 1);
  display.display();
  gHoldUntil = millis() + 2500;
}

void uiMain(float db, bool wifiOk, uint16_t segundosEnvio, const char* status) {
  if (!gOk) return;
  if ((int32_t)(millis() - gHoldUntil) < 0) return;

  limpar();

  // cabecalho
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("DECIBEIS"));
  display.setCursor(96, 0);
  display.print(wifiOk ? F("WIFI") : F("OFF"));
  display.drawFastHLine(0, 8, SCREEN_WIDTH, SSD1306_WHITE);

  // valor grande
  float d1 = roundf(db * 10.0f) / 10.0f;
  int inteiro = (int)d1;
  int dec = (int)lroundf((d1 - inteiro) * 10.0f);
  if (dec >= 10) { inteiro++; dec = 0; }

  char num[8];
  snprintf(num, sizeof(num), "%d", inteiro);
  display.setTextSize(3);
  display.setCursor(2, 10);
  display.print(num);

  char frac[6];
  snprintf(frac, sizeof(frac), ".%d", dec);
  display.setTextSize(1);
  display.setCursor(2 + (int16_t)strlen(num) * 18 + 2, 27);
  display.print(frac);

  display.setTextSize(2);
  display.setCursor(100, 14);
  display.print(F("dB"));

  // classificacao
  const char* c = dbClassificacao(db);
  display.setTextSize(1);
  if (db >= DB_WARN_MAX) {
    display.fillRect(0, 36, SCREEN_WIDTH, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  }
  centro(c, 37, 1);
  display.setTextColor(SSD1306_WHITE);

  // barra horizontal
  float pct = (db - LED_DB_MIN) / (LED_DB_MAX - LED_DB_MIN);
  if (pct < 0) pct = 0;
  if (pct > 1) pct = 1;
  display.drawRect(0, 47, SCREEN_WIDTH, 8, SSD1306_WHITE);
  int16_t wBar = (int16_t)(124.0f * pct);
  if (wBar > 0) display.fillRect(2, 49, wBar, 4, SSD1306_WHITE);

  // rodape: tempo ate o envio + ultimo resultado
  char env[16];
  snprintf(env, sizeof(env), "env %02u:%02u",
           (unsigned)(segundosEnvio / 60), (unsigned)(segundosEnvio % 60));
  display.setCursor(0, 56);
  display.print(env);

  if (!wifiOk) {
    display.setCursor(SCREEN_WIDTH - 42, 56);
    display.print(F("BOOT 3s"));
  } else if (status && status[0]) {
    int16_t w = (int16_t)strlen(status) * 6;
    display.setCursor(SCREEN_WIDTH - w, 56);
    display.print(status);
  }

  display.display();
}
