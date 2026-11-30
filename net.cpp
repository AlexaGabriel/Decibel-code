#include "net.h"
#include "config.h"
#include "settings.h"
#include "audio_db.h"
#include "ui_oled.h"
#include "ui_html.h"

#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>

static WebServer server(80);
static WiFiManager wm;

static bool     gServerIniciado = false;
static bool     gWifiOk = false;
static bool     gMdnsOk = false;
static uint32_t gUltimaTentativaWifi = 0;
static uint32_t gJanelaInicio = 0;

static UploadStatus gUploadStatus = UPLOAD_NONE;
static String       gUploadMsg = "aguardando";
static uint32_t     gUploadEm = 0;
static float        gUltimoEnviado = 0;

// ============================================================
//  Helpers
// ============================================================
static void copiar(char* dst, size_t max, const char* src) {
  if (!src) src = "";
  strncpy(dst, src, max - 1);
  dst[max - 1] = 0;
}

static String urlDoSite() {
  String u(settings.siteUrl);
  u.trim();
  while (u.endsWith("/")) u.remove(u.length() - 1);
  if (u.length() == 0) return u;
  if (u.endsWith("/api/infos")) return u;
  if (u.endsWith("/api")) return u + "/infos";
  return u + "/api/infos";
}

static void definirUpload(UploadStatus st, const String& msg) {
  gUploadStatus = st;
  gUploadMsg = msg;
  gUploadEm = millis();
  Serial.printf("[envio] %s\n", msg.c_str());
}

static uint32_t periodoMs() {
  return (uint32_t)settings.periodSec * 1000UL;
}

static void iniciarMdns() {
  if (gMdnsOk) return;
  if (MDNS.begin(MDNS_NAME)) {
    MDNS.addService("http", "tcp", 80);
    gMdnsOk = true;
    Serial.printf("[mdns] http://%s.local\n", MDNS_NAME);
  }
}

// ============================================================
//  Envio para o site
// ============================================================
static void postarDb(float db) {
  if (WiFi.status() != WL_CONNECTED) {
    definirUpload(UPLOAD_OFFLINE, "offline");
    return;
  }
  if (settings.siteUrl[0] == 0) {
    definirUpload(UPLOAD_NO_URL, "sem URL");
    return;
  }

  String url = urlDoSite();
  if (url.length() == 0) {
    definirUpload(UPLOAD_NO_URL, "sem URL");
    return;
  }

  JsonDocument doc;
  doc["local"] = settings.local;
  doc["decibeis"] = roundf(db * 10.0f) / 10.0f;
  String corpo;
  serializeJson(doc, corpo);

  HTTPClient http;
  http.setTimeout(UPLOAD_TIMEOUT_MS);
  http.setReuse(false);

  int codigo = -1;
  if (url.startsWith("https://")) {
    WiFiClientSecure client;
    client.setInsecure();
    if (!http.begin(client, url)) {
      definirUpload(UPLOAD_HTTP, "host invalido");
      return;
    }
    http.addHeader("Content-Type", "application/json");
    codigo = http.POST(corpo);
    http.end();
  } else {
    WiFiClient client;
    if (!http.begin(client, url)) {
      definirUpload(UPLOAD_HTTP, "host invalido");
      return;
    }
    http.addHeader("Content-Type", "application/json");
    codigo = http.POST(corpo);
    http.end();
  }

  if (codigo >= 200 && codigo < 300) {
    gUltimoEnviado = roundf(db * 10.0f) / 10.0f;
    char msg[40];
    snprintf(msg, sizeof(msg), "OK %.1f dB", db);
    definirUpload(UPLOAD_OK, msg);
  } else if (codigo > 0) {
    char msg[24];
    snprintf(msg, sizeof(msg), "HTTP %d", codigo);
    definirUpload(UPLOAD_HTTP, msg);
  } else {
    definirUpload(UPLOAD_HTTP, "sem resposta");
  }
}

void netForceUpload() {
  if (WiFi.status() != WL_CONNECTED) {
    definirUpload(UPLOAD_OFFLINE, "offline");
    return;
  }
  if (settings.siteUrl[0] == 0) {
    definirUpload(UPLOAD_NO_URL, "sem URL");
    return;
  }
  postarDb(audioDbAveragePreview());
}

static void talvezEnviar() {
  uint32_t agora = millis();
  if (gJanelaInicio == 0) gJanelaInicio = agora;
  if ((uint32_t)(agora - gJanelaInicio) < periodoMs()) return;

  gJanelaInicio = agora;

  float media = audioDbTakeAverage();
  if (WiFi.status() != WL_CONNECTED) {
    definirUpload(UPLOAD_OFFLINE, "offline");
    return;
  }
  if (settings.siteUrl[0] == 0) {
    definirUpload(UPLOAD_NO_URL, "sem URL");
    return;
  }
  postarDb(media);
}

// ============================================================
//  Estado em JSON (painel + API)
// ============================================================
String netStateJson() {
  JsonDocument doc;
  float db = audioDb();

  doc["device"]        = DEVICE_NAME;
  doc["fw"]            = FW_VERSION;
  doc["db"]            = roundf(db * 10.0f) / 10.0f;
  doc["db_raw"]        = roundf(audioDbRaw() * 10.0f) / 10.0f;
  doc["classificacao"] = dbClassificacao(db);
  doc["wifi"]          = (WiFi.status() == WL_CONNECTED);
  doc["ssid"]          = (WiFi.status() == WL_CONNECTED) ? WiFi.SSID() : String("");
  doc["ip"]            = WiFi.localIP().toString();
  doc["rssi"]          = WiFi.RSSI();
  doc["local"]         = settings.local;
  doc["site"]          = settings.siteUrl;
  doc["offset"]        = roundf(settings.calibOffset * 10.0f) / 10.0f;
  doc["period"]        = settings.periodSec;
  doc["brightness"]    = settings.ledBrightness;
  doc["seconds_to_upload"] = netSecondsToUpload();
  doc["last_upload"]   = (uint8_t)gUploadStatus;
  doc["last_upload_msg"] = gUploadMsg;
  doc["last_sent_db"]  = gUltimoEnviado;
  doc["upload_age_s"]  = gUploadEm ? (uint32_t)((millis() - gUploadEm) / 1000) : 0;
  doc["sample_rate"]   = audioSampleRate();
  doc["dc"]            = audioDc();
  doc["windows"]       = audioWindows();
  doc["uptime"]        = (uint32_t)(millis() / 1000);
  doc["ap"]            = AP_NAME;

  String saida;
  serializeJson(doc, saida);
  return saida;
}

// ============================================================
//  Handlers do painel
// ============================================================
static void handleRoot() {
  server.send_P(200, "text/html", UI_HTML);
}

static void handleState() {
  server.send(200, "application/json; charset=utf-8", netStateJson());
}

static void handleConfig() {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    server.send(400, "application/json; charset=utf-8", "{\"erro\":\"json invalido\"}");
    return;
  }

  if (doc["site"].is<const char*>()) {
    copiar(settings.siteUrl, sizeof(settings.siteUrl), doc["site"].as<const char*>());
  }
  if (doc["local"].is<const char*>()) {
    String local = doc["local"].as<String>();
    local.trim();
    if (local.length() >= 2) {
      copiar(settings.local, sizeof(settings.local), local.c_str());
    }
  }
  if (doc["offset"].is<int>() || doc["offset"].is<float>()) {
    settings.calibOffset = doc["offset"].as<float>();
  }
  if (doc["period"].is<int>() || doc["period"].is<float>()) {
    settings.periodSec = (uint16_t)doc["period"].as<int>();
  }
  if (doc["brightness"].is<int>() || doc["brightness"].is<float>()) {
    int brilho = doc["brightness"].as<int>();
    if (brilho < 0) brilho = 0;
    if (brilho > 255) brilho = 255;
    settings.ledBrightness = (uint8_t)brilho;
  }

  settingsSave();
  server.send(200, "application/json; charset=utf-8", netStateJson());
}

static void handleUpload() {
  netForceUpload();
  server.send(200, "application/json; charset=utf-8", netStateJson());
}

static void handleWifiReset() {
  server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  delay(300);
  netResetWifi();
}

static void handleRestart() {
  server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
  delay(300);
  ESP.restart();
}

static void handleNotFound() {
  server.send(404, "application/json; charset=utf-8", "{\"erro\":\"rota nao encontrada\"}");
}

static void iniciarServidor() {
  if (gServerIniciado) return;

  server.enableCORS(true);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/config", HTTP_POST, handleConfig);
  server.on("/api/upload", HTTP_POST, handleUpload);
  server.on("/api/wifi/reset", HTTP_POST, handleWifiReset);
  server.on("/api/restart", HTTP_POST, handleRestart);
  server.onNotFound(handleNotFound);
  server.begin();

  gServerIniciado = true;
  Serial.println(F("[web] painel em http://<ip-do-esp>/"));
}

// ============================================================
//  Wi-Fi
// ============================================================
static void apCallback(WiFiManager*) {
  uiPortal(AP_NAME, "192.168.4.1");
}

void netBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);

  wm.setDebugOutput(false);
  wm.setConnectTimeout(WIFI_CONNECT_TIMEOUT_S);
  wm.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT_S);
  wm.setAPCallback(apCallback);
  wm.setTitle("Decibel Monitor");

  uiConnecting("rede salva");
  bool ok = wm.autoConnect(AP_NAME, AP_PASS);

  if (ok && WiFi.status() == WL_CONNECTED) {
    gWifiOk = true;
    iniciarMdns();
    Serial.printf("[wifi] conectado em %s (%s)\n",
                  WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
    uiConnected(WiFi.localIP().toString().c_str());
  } else {
    gWifiOk = false;
    Serial.println(F("[wifi] sem conexao; seguindo offline"));
    uiMessage("SEM WI-FI", "segure BOOT 3s");
  }

  iniciarServidor();
  gJanelaInicio = millis();
}

void netTick() {
  if (gServerIniciado) server.handleClient();

  bool conectado = (WiFi.status() == WL_CONNECTED);
  if (conectado && !gWifiOk) {
    gWifiOk = true;
    iniciarMdns();
    Serial.printf("[wifi] reconectado: %s\n", WiFi.localIP().toString().c_str());
    uiConnected(WiFi.localIP().toString().c_str());
  } else if (!conectado && gWifiOk) {
    gWifiOk = false;
    Serial.println(F("[wifi] desconectado"));
  }

  if (!conectado && (millis() - gUltimaTentativaWifi > WIFI_RETRY_MS)) {
    gUltimaTentativaWifi = millis();
    WiFi.reconnect();
  }

  talvezEnviar();
}

// ============================================================
//  Consultas
// ============================================================
bool netWifiOk() {
  return WiFi.status() == WL_CONNECTED;
}

String netIp() {
  return WiFi.localIP().toString();
}

String netSsid() {
  return WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String("");
}

int32_t netRssi() {
  return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
}

uint16_t netSecondsToUpload() {
  uint32_t p = periodoMs();
  if (gJanelaInicio == 0) return (uint16_t)settings.periodSec;
  uint32_t decorrido = millis() - gJanelaInicio;
  if (decorrido >= p) return 0;
  return (uint16_t)((p - decorrido + 999) / 1000);
}

UploadStatus netLastUploadStatus() {
  return gUploadStatus;
}

const char* netLastUploadShort() {
  switch (gUploadStatus) {
    case UPLOAD_OK:      return "OK";
    case UPLOAD_HTTP:    return "ERRO";
    case UPLOAD_NO_URL:  return "sem URL";
    case UPLOAD_OFFLINE: return "offline";
    default:             return "aguard.";
  }
}

const char* netLastUploadMsg() {
  return gUploadMsg.c_str();
}

float netLastSentDb() {
  return gUltimoEnviado;
}

void netResetWifi() {
  uiMessage("APAGANDO WIFI", "reiniciando...");
  wm.resetSettings();
  WiFi.disconnect(true, true);
  delay(300);
  ESP.restart();
}
