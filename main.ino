// ============================================================
//   DECIBEL MONITOR
//   ESP32 + OLED SSD1306 + MAX4466 + barra WS2812B (8 LEDs)
//
//   - mede o nivel de ruido (dB) continuamente
//   - mostra o valor e a classificacao no OLED
//   - barra de LEDs verde -> amarelo -> vermelho
//   - envia a media para o Decibel_monitor a cada 3 minutos
//   - portal cativo (WiFiManager) para trocar a rede sem PC
//   - painel web local para URL do site, local e calibracao
// ============================================================

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>

#include "config.h"
#include "settings.h"
#include "audio_db.h"
#include "leds.h"
#include "ui_oled.h"
#include "net.h"

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

static uint32_t gUltimoUi = 0;
static uint32_t gBtnDown = 0;
static bool     gBtnArmado = false;

void setup() {
  Serial.begin(115200);
  delay(150);
  Serial.printf("\n%s v%s\n", DEVICE_NAME, FW_VERSION);

  settingsLoad();
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  ledsInit();
  uiInit();
  audioInit();

  // tenta o Wi-Fi salvo; se nao der, abre o portal cativo
  netBegin();

  Serial.printf("[cfg] local=\"%s\" site=\"%s\" offset=%.1f periodo=%us\n",
                settings.local, settings.siteUrl,
                settings.calibOffset, (unsigned)settings.periodSec);
}

void loop() {
  audioTick();
  netTick();

  float db = audioDb();
  ledsUpdate(db);

  uint32_t agora = millis();
  if (agora - gUltimoUi >= 150) {
    gUltimoUi = agora;
    uiMain(db, netWifiOk(), netSecondsToUpload(), netLastUploadShort());
  }

  // segurar o BOOT por 3 s apaga a rede salva e volta ao portal
  int botao = digitalRead(BUTTON_PIN);
  if (botao == HIGH) {
    gBtnArmado = true;
    gBtnDown = 0;
  } else if (gBtnArmado) {
    if (gBtnDown == 0) {
      gBtnDown = agora;
    } else if (agora - gBtnDown >= BUTTON_HOLD_MS) {
      gBtnDown = 0;
      gBtnArmado = false;
      netResetWifi();
    }
  }

  delay(1);
}
