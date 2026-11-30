#pragma once
#include <Arduino.h>

// ============================================================
//  Wi-Fi (portal cativo), painel web e envio para o site
// ============================================================

enum UploadStatus : uint8_t {
  UPLOAD_NONE = 0,   // ainda nao enviou
  UPLOAD_OK,         // 2xx
  UPLOAD_HTTP,       // falha de rede/HTTP
  UPLOAD_NO_URL,     // URL nao configurada
  UPLOAD_OFFLINE     // sem Wi-Fi
};

void netBegin();
void netTick();

bool        netWifiOk();
String      netIp();
String      netSsid();
int32_t     netRssi();
uint16_t    netSecondsToUpload();
UploadStatus netLastUploadStatus();
const char* netLastUploadShort();
const char* netLastUploadMsg();
float       netLastSentDb();
String      netStateJson();

void netForceUpload();
void netResetWifi();
