#include "settings.h"
#include <Preferences.h>

Settings settings;

static Preferences prefs;

static void copiar(char* dst, size_t max, const char* src) {
  if (!src) src = "";
  strncpy(dst, src, max - 1);
  dst[max - 1] = 0;
}

void settingsSanitize() {
  settings.siteUrl[sizeof(settings.siteUrl) - 1] = 0;
  settings.local[sizeof(settings.local) - 1] = 0;

  // remove espacos das pontas
  String site(settings.siteUrl);
  site.trim();
  copiar(settings.siteUrl, sizeof(settings.siteUrl), site.c_str());

  String local(settings.local);
  local.trim();
  if (local.length() < 2) local = DEFAULT_LOCAL;
  if (local.length() > (int)sizeof(settings.local) - 1) {
    local = local.substring(0, sizeof(settings.local) - 1);
  }
  copiar(settings.local, sizeof(settings.local), local.c_str());

  if (settings.periodSec < UPLOAD_PERIOD_MIN_S) settings.periodSec = UPLOAD_PERIOD_MIN_S;
  if (settings.periodSec > UPLOAD_PERIOD_MAX_S) settings.periodSec = UPLOAD_PERIOD_MAX_S;

  if (settings.calibOffset < -20.0f) settings.calibOffset = -20.0f;
  if (settings.calibOffset > 140.0f) settings.calibOffset = 140.0f;
}

void settingsLoad() {
  copiar(settings.siteUrl, sizeof(settings.siteUrl), "");
  copiar(settings.local, sizeof(settings.local), DEFAULT_LOCAL);
  settings.calibOffset   = DB_OFFSET_DEFAULT;
  settings.ledBrightness = LED_BRIGHTNESS_DEFAULT;
  settings.periodSec     = UPLOAD_PERIOD_DEFAULT_S;

  prefs.begin("decibel", true);
  String site  = prefs.getString("site", "");
  String local = prefs.getString("local", DEFAULT_LOCAL);
  settings.calibOffset   = prefs.getFloat("calib", DB_OFFSET_DEFAULT);
  settings.ledBrightness = prefs.getUChar("bright", LED_BRIGHTNESS_DEFAULT);
  settings.periodSec     = prefs.getUShort("period", UPLOAD_PERIOD_DEFAULT_S);
  prefs.end();

  copiar(settings.siteUrl, sizeof(settings.siteUrl), site.c_str());
  copiar(settings.local, sizeof(settings.local), local.c_str());
  settingsSanitize();
}

void settingsSave() {
  settingsSanitize();
  prefs.begin("decibel", false);
  prefs.putString("site", settings.siteUrl);
  prefs.putString("local", settings.local);
  prefs.putFloat("calib", settings.calibOffset);
  prefs.putUChar("bright", settings.ledBrightness);
  prefs.putUShort("period", settings.periodSec);
  prefs.end();
}
