#include "audio_db.h"
#include "config.h"
#include "settings.h"
#include <math.h>

static uint32_t gRate          = AUDIO_SAMPLE_RATE;
static uint32_t gPeriodUs      = 125;
static uint16_t gWindowSamples = 160;
static uint32_t gNextSample    = 0;

static float    gDc        = 2048.0f;
static double   gSumSq     = 0;
static uint16_t gCount     = 0;
static bool     gTemDb     = false;
static float    gDb        = 50.0f;
static float    gRawDb     = 5.0f;

static double   gEnergySum   = 0;
static uint32_t gEnergyCount = 0;
static uint32_t gWindows     = 0;

static void fecharJanela() {
  float rms = sqrtf((float)(gSumSq / (double)gCount));
  float volts = rms * 3.3f / 4095.0f;
  if (volts < DB_VREF) volts = DB_VREF;

  float raw = 20.0f * log10f(volts / DB_VREF);
  float db  = raw + settings.calibOffset;
  if (db < DB_MIN) db = DB_MIN;
  if (db > DB_MAX) db = DB_MAX;

  gRawDb = raw;
  if (!gTemDb) {
    gDb = db;
    gTemDb = true;
  } else {
    gDb += (db - gDb) * 0.25f;
  }

  // media energetica (Leq): 10*log10(media(10^(dB/10)))
  gEnergySum += pow(10.0, (double)db / 10.0);
  gEnergyCount++;
  gWindows++;

  gSumSq = 0;
  gCount = 0;
}

static void processarAmostra(int v) {
  // media lenta remove o offset de VCC/2 do MAX4466
  gDc += ((float)v - gDc) * 0.002f;
  float d = (float)v - gDc;
  gSumSq += (double)d * (double)d;
  gCount++;
  if (gCount >= gWindowSamples) fecharJanela();
}

void audioInit() {
  pinMode(MIC_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(MIC_PIN, MIC_ATTEN);
  delay(30);

  // mede a taxa real do analogRead e o offset DC inicial
  uint32_t soma = 0;
  uint32_t t0 = micros();
  for (int i = 0; i < 200; i++) soma += (uint32_t)analogRead(MIC_PIN);
  uint32_t dt = micros() - t0;
  if (dt == 0) dt = 1;

  uint32_t rate = (uint32_t)((200ULL * 1000000ULL) / dt);
  if (rate > AUDIO_SAMPLE_RATE) rate = AUDIO_SAMPLE_RATE;
  if (rate < 2000) rate = 2000;

  gRate = rate;
  gPeriodUs = 1000000UL / gRate;
  gWindowSamples = (uint16_t)((gRate * AUDIO_WINDOW_MS) / 1000);
  if (gWindowSamples < 8) gWindowSamples = 8;

  gDc = (float)soma / 200.0f;
  gSumSq = 0;
  gCount = 0;
  gNextSample = micros();

  Serial.printf("[db] ADC a %u Hz, janela %u amostras, DC %.0f\n",
                (unsigned)gRate, (unsigned)gWindowSamples, gDc);
}

void audioTick() {
  uint32_t agora = micros();
  int32_t atraso = (int32_t)(agora - gNextSample);
  if (atraso < 0) return;

  int n = atraso / (int32_t)gPeriodUs + 1;
  if (n > 8) n = 8;   // nao come a CPU: o Wi-Fi precisa dela

  for (int i = 0; i < n; i++) processarAmostra(analogRead(MIC_PIN));
  gNextSample += (uint32_t)n * gPeriodUs;

  // se ficou muito para tras (upload/portal bloqueou), recomeca do agora
  if ((int32_t)(micros() - gNextSample) > 50000) gNextSample = micros();
}

float audioDb() {
  return gDb;
}

float audioDbRaw() {
  return gRawDb;
}

float audioDbAveragePreview() {
  if (gEnergyCount == 0) return gDb;
  return (float)(10.0 * log10(gEnergySum / (double)gEnergyCount));
}

float audioDbTakeAverage() {
  float out = audioDbAveragePreview();
  gEnergySum = 0;
  gEnergyCount = 0;
  return out;
}

void audioDbResetAverage() {
  gEnergySum = 0;
  gEnergyCount = 0;
}

uint16_t audioSampleRate() {
  return (uint16_t)gRate;
}

uint16_t audioDc() {
  return (uint16_t)(gDc + 0.5f);
}

uint32_t audioWindows() {
  return gWindows;
}

const char* dbClassificacao(float db) {
  if (db >= DB_DANGER_MAX) return "MUITO PERIGOSO";
  if (db >= DB_WARN_MAX)   return "PERIGOSO";
  if (db >= DB_SAFE_MAX)   return "ATENCAO";
  return "SEGURO";
}
