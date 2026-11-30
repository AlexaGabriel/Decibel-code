#include "leds.h"
#include "config.h"
#include "settings.h"
#include <Adafruit_NeoPixel.h>
#include <math.h>

static Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
static uint32_t gUltimoShow = 0;

// cor fixa por posicao: 4 verdes, 2 amarelos, 2 vermelhos
static uint32_t corDaPosicao(int i) {
  if (i < 4) return strip.Color(0, 200, 0);
  if (i < 6) return strip.Color(255, 170, 0);
  return strip.Color(255, 0, 0);
}

void ledsInit() {
  strip.begin();
  strip.setBrightness(settings.ledBrightness);
  strip.clear();
  strip.show();
}

void ledsUpdate(float db) {
  uint32_t agora = millis();
  if (agora - gUltimoShow < 30) return;   // ~33 fps e suficiente
  gUltimoShow = agora;

  strip.setBrightness(settings.ledBrightness);

  int nivel = 0;
  if (db >= LED_DB_MAX) {
    nivel = LED_COUNT;
  } else if (db > LED_DB_MIN) {
    float pct = (db - LED_DB_MIN) / (LED_DB_MAX - LED_DB_MIN);
    nivel = (int)lroundf(pct * LED_COUNT);
  }
  if (nivel < 0) nivel = 0;
  if (nivel > LED_COUNT) nivel = LED_COUNT;

  bool perigo = (db >= DB_DANGER_MAX);

  for (int i = 0; i < LED_COUNT; i++) {
    uint32_t cor = 0;
    if (perigo) {
      // acima de 85 dB: tudo vermelho piscando
      if (((agora / 250) % 2) == 0) cor = strip.Color(255, 0, 0);
    } else if (i < nivel) {
      cor = corDaPosicao(i);
    }
    strip.setPixelColor(i, cor);
  }
  strip.show();
}
