#pragma once
#include <Arduino.h>

// ============================================================
//  Medicao de decibeis com o MAX4466 no ADC1
//  - amostragem nao bloqueante
//  - RMS por janela, remocao do offset DC
//  - acumulador de energia para a media (Leq) do envio
// ============================================================

void audioInit();
void audioTick();

float audioDb();                 // valor calibrado e suavizado (para tela/LEDs)
float audioDbRaw();              // valor antes do offset de calibracao
float audioDbAveragePreview();   // media acumulada atual, sem zerar
float audioDbTakeAverage();      // media acumulada atual e zera
void  audioDbResetAverage();

uint16_t audioSampleRate();      // taxa real medida no boot (Hz)
uint16_t audioDc();              // offset DC medido (0..4095)
uint32_t audioWindows();         // janelas fechadas desde o boot

const char* dbClassificacao(float db);
