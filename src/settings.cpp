#include "settings.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

Settings settings;

static const char *CONFIG_PATH = "/config.json";

static void copyStr(char *dst, size_t len, const char *src) {
  if (!src || src == dst) return;
  strncpy(dst, src, len - 1);
  dst[len - 1] = '\0';
}

bool loadSettings() {
  File f = LittleFS.open(CONFIG_PATH, "r");
  if (!f) return false;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return false;

  Settings &s = settings;
  copyStr(s.deviceName, sizeof(s.deviceName), doc["deviceName"] | (const char *)s.deviceName);
  copyStr(s.password, sizeof(s.password), doc["password"] | (const char *)s.password);
  s.relayPin = doc["relayPin"] | s.relayPin;
  s.relayActiveLow = doc["relayActiveLow"] | s.relayActiveLow;
  s.powerOnState = doc["powerOnState"] | s.powerOnState;
  s.pulseMs = doc["pulseMs"] | s.pulseMs;
  s.autoOffMin = doc["autoOffMin"] | s.autoOffMin;
  s.scheduleEnabled = doc["scheduleEnabled"] | s.scheduleEnabled;
  s.onMinute = doc["onMinute"] | s.onMinute;
  s.offMinute = doc["offMinute"] | s.offMinute;
  copyStr(s.tz, sizeof(s.tz), doc["tz"] | (const char *)s.tz);
  s.powerMode = doc["powerMode"] | s.powerMode;
  s.txPowerDbm = doc["txPowerDbm"] | s.txPowerDbm;
  s.deepSleepWired = doc["deepSleepWired"] | s.deepSleepWired;
  s.sleepWhenOff = doc["sleepWhenOff"] | s.sleepWhenOff;
  s.batteryMonitor = doc["batteryMonitor"] | s.batteryMonitor;
  s.batteryScale = doc["batteryScale"] | s.batteryScale;
  s.batteryCutoff = doc["batteryCutoff"] | s.batteryCutoff;
  s.alexaEnabled = doc["alexaEnabled"] | s.alexaEnabled;
  s.githubUpdates = doc["githubUpdates"] | s.githubUpdates;
  return true;
}

bool saveSettings() {
  JsonDocument doc;
  const Settings &s = settings;
  doc["deviceName"] = s.deviceName;
  doc["password"] = s.password;
  doc["relayPin"] = s.relayPin;
  doc["relayActiveLow"] = s.relayActiveLow;
  doc["powerOnState"] = s.powerOnState;
  doc["pulseMs"] = s.pulseMs;
  doc["autoOffMin"] = s.autoOffMin;
  doc["scheduleEnabled"] = s.scheduleEnabled;
  doc["onMinute"] = s.onMinute;
  doc["offMinute"] = s.offMinute;
  doc["tz"] = s.tz;
  doc["powerMode"] = s.powerMode;
  doc["txPowerDbm"] = s.txPowerDbm;
  doc["deepSleepWired"] = s.deepSleepWired;
  doc["sleepWhenOff"] = s.sleepWhenOff;
  doc["batteryMonitor"] = s.batteryMonitor;
  doc["batteryScale"] = s.batteryScale;
  doc["batteryCutoff"] = s.batteryCutoff;
  doc["alexaEnabled"] = s.alexaEnabled;
  doc["githubUpdates"] = s.githubUpdates;

  File f = LittleFS.open(CONFIG_PATH, "w");
  if (!f) return false;
  serializeJson(doc, f);
  f.close();
  return true;
}
