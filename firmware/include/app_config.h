#pragma once

#include <Arduino.h>

#include "config.h"
#include "printer_model_overrides.h"

// displayOffMin value: dim on the idle timer and leave the backlight on.
constexpr int kDisplayOffNever = 0;

// Runtime configuration, persisted in NVS (Preferences namespace "cfg"). Each
// field defaults to its compile-time macro (config.h / secrets.h) on first boot,
// so an unprovisioned device behaves exactly as before. Once saved from the
// on-device WiFi setup screen or the web config page, NVS wins and no reflash /
// secrets.h edit is needed to change settings.
struct AppConfig {
  String wifiSsid;
  String wifiPassword;
  String mqttHost;
  int mqttPort = MQTT_PORT;
  String mqttUsername;
  String mqttPassword;
  String topicPrefix;
  bool spoolyDirect = false;
  printer_model_overrides::Store printerModels;  // local display-only fallbacks
  String spoolyKey;
  int haPrinterId = FILAMAN_PRINTER_ID;
  int spoolyPrinterId = 0;
  String filamanBaseUrl;
  String filamanApiKey;
  int filamanPrinterId = FILAMAN_PRINTER_ID;
  bool filamanTlsInsecure = FILAMAN_TLS_INSECURE;
  String otaHostname;
  bool mdnsEnabled = true;  // answer to <hostname>.local (mDNS)
  String otaPassword;
  int displayDimMin = 5;       // 0 (Never), 5, 10, 15, 30
  int displayOffMin = 15;      // 5, 10, 15, 30, or kDisplayOffNever
  int displayFullBrightPct = 100;   // 50, 75, 100
  int displayWhiteBalance = 0;    // 0 = default, 1..4 = progressively warmer
  int displayDimBrightPct = 20;     // 10, 20, 35
  int spoolLowPct = SPOOL_LOW_PERCENT;        // 20, 30, 40
  int spoolCritPct = SPOOL_CRITICAL_PERCENT;  // 10, 15, 20
  int idleReturnSec = 60;           // 0 (off), 60, 180
  bool displayFlipped = false;      // rotate the picture and touch 180 degrees
  String displayTimezone;
  bool nfcEnabled = false;          // optional external PN532 on 7B UART header
  bool autoCheckUpdates = true;    // periodically poll GitHub for newer firmware
  bool betaUpdates = false;         // also offer GitHub pre-releases (beta channel)

  void load();               // read all fields from NVS (macro = default)
  void save() const;         // persist all fields to NVS
  void factoryReset();       // clear NVS namespace "cfg" and reload compile-time defaults
  bool wifiConfigured() const;  // true once a real SSID is set (not the sentinel)
  void setWifi(const String &ssid, const String &pass);  // set + persist just WiFi
  void setFilamanPrinterId(int id);  // remember the on-screen printer choice
  void setFilamanBaseUrl(const String &url);  // persist a URL that actually answered
  void setDisplayTimeouts(int dimMin, int offMin);  // minutes; dim shorter than off, or off never
  void setDisplayBrightness(int fullPct, int dimPct);
  void setDisplayWhiteBalance(int level);
  void setSpoolThresholds(int lowPct, int critPct);
  void setIdleReturnSec(int sec);
  void setDisplayFlipped(bool flipped);
  void setNfcEnabled(bool enabled);
  bool setPrinterModelFallback(const String &sourceKey, const String &model);
  String printerModelForDisplay(const String &sourceKey, const String &reported) const {
    return String(printer_model_overrides::effective(printerModels, spoolyDirect, sourceKey.c_str(), reported.c_str()).c_str());
  }
  void setAutoCheckUpdates(bool enabled);
  void setBetaUpdates(bool enabled);
};

// Process-wide config singleton (house style, like `displayMqtt`).
AppConfig &config();
