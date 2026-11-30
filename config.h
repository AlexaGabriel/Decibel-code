#pragma once
#include <Arduino.h>

// ============================================================
//  DECIBEL MONITOR - configuracao central
// ============================================================

#define DEVICE_NAME    "DecibelMonitor"
#define FW_VERSION     "1.0.0"
#define MDNS_NAME      "decibel"

// ---------- Pinos ----------
// OLED SSD1306 128x64 (I2C)
#define I2C_SDA         21
#define I2C_SCL         22
#define OLED_ADDRESS    0x3C
#define SCREEN_WIDTH    128
#define SCREEN_HEIGHT   64

// Microfone MAX4466 (analogico no ADC1)
#define MIC_PIN         34      // ADC1_CH6, somente entrada
#define MIC_ATTEN       ADC_11db

// Barra WS2812B (8 LEDs)
#define LED_PIN         27
#define LED_COUNT       8
#define LED_BRIGHTNESS_DEFAULT 80

// Botao BOOT da placa (segurar para reabrir o portal Wi-Fi)
#define BUTTON_PIN      0
#define BUTTON_HOLD_MS  3000UL

// ---------- Wi-Fi (portal cativo) ----------
#define AP_NAME              "DecibelMonitor"
#define AP_PASS              "decibel123"   // minimo 8 caracteres
#define WIFI_CONNECT_TIMEOUT_S  20
#define WIFI_PORTAL_TIMEOUT_S  300
#define WIFI_RETRY_MS        30000UL

// ---------- Medicao ----------
#define AUDIO_SAMPLE_RATE   8000    // taxa alvo; a real e medida no boot
#define AUDIO_WINDOW_MS     20      // janela de calculo do RMS
#define DB_VREF             0.001f  // tensao de referencia (calibravel)
#define DB_OFFSET_DEFAULT   45.0f   // offset padrao de calibracao
#define DB_MIN              30.0f
#define DB_MAX              120.0f

// ---------- Limiares de perigo ----------
#define DB_SAFE_MAX     65.0f   // < 65  seguro
#define DB_WARN_MAX     75.0f   // 65..74,9 atencao
#define DB_DANGER_MAX   85.0f   // 75..84,9 perigoso; >= 85 muito perigoso

// ---------- Barra de LED ----------
#define LED_DB_MIN      40.0f
#define LED_DB_MAX      95.0f

// ---------- Envio para o site ----------
#define UPLOAD_PERIOD_DEFAULT_S 180
#define UPLOAD_PERIOD_MIN_S     60
#define UPLOAD_PERIOD_MAX_S     3600
#define UPLOAD_TIMEOUT_MS       8000
#define DEFAULT_LOCAL           "Ambiente"
