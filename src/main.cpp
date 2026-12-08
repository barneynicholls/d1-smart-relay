// D1 Smart Relay
// Wemos D1 mini + battery shield + relay on D6.
// Web UI, Alexa (local Hue emulation), schedule, OTA, GitHub self-update and
// aggressive power saving.

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESP8266httpUpdate.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <WiFiClientSecureBearSSL.h>
#include <fauxmoESP.h>
#include <time.h>

#include "settings.h"
#include "version.h"
#include "icons.h"
#include "web_page.h"
#include "wifi_setup.h"

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
static const uint32_t RTC_MAGIC = 0xD1A7C0DE;
static const uint32_t MAX_SLEEP_CHUNK_S = 3UL * 3600UL;      // ESP8266 can sleep ~3.5 h at most
static const uint32_t IDLE_BEFORE_SLEEP_MS = 5UL * 60UL * 1000UL;
static const uint32_t BOOST_AFTER_BOOT_MS = 3UL * 60UL * 1000UL;  // stay fully awake so Alexa can find us
static const uint32_t LOW_BATTERY_RECHECK_S = 3600;
static const char *STATE_PATH = "/state";

// ---------------------------------------------------------------------------
// RTC memory survives deep sleep and resets (not power loss). Used to chain
// several deep-sleep periods together without switching the radio on.
// ---------------------------------------------------------------------------
struct RtcData {
  uint32_t magic;
  uint32_t sleepRemainingS;  // seconds still to sleep
  uint32_t rfDisabled;       // 1 if this boot started with the radio disabled
  uint32_t lowBattery;       // 1 if we are sleeping because the battery was low
  uint32_t check;
};

static RtcData rtc;

static uint32_t rtcCheck(const RtcData &d) {
  return d.magic ^ (d.sleepRemainingS * 2654435761UL) ^ (d.rfDisabled << 8) ^ (d.lowBattery << 16) ^ 0x5A5A5A5A;
}

static void rtcLoad() {
  if (!ESP.rtcUserMemoryRead(0, reinterpret_cast<uint32_t *>(&rtc), sizeof(rtc)) || rtc.magic != RTC_MAGIC ||
      rtc.check != rtcCheck(rtc)) {
    memset(&rtc, 0, sizeof(rtc));
    rtc.magic = RTC_MAGIC;
  }
}

static void rtcSave() {
  rtc.magic = RTC_MAGIC;
  rtc.check = rtcCheck(rtc);
  ESP.rtcUserMemoryWrite(0, reinterpret_cast<uint32_t *>(&rtc), sizeof(rtc));
}

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------
AsyncWebServer server(80);
fauxmoESP fauxmo;

static String hostName;
static bool relayOn = false;
static uint32_t relayOnAt = 0;
static bool pulseActive = false;

// One-off "on for N minutes" timer from the timer buttons.
static bool timerActive = false;
static uint32_t timerStartedAt = 0;
static uint32_t timerDurationMs = 0;
static uint16_t timerMinutes = 0;      // what was asked for, so the UI can highlight its button
static bool timerUntilSchedule = false;
static uint32_t pulseStartedAt = 0;

static uint32_t lastActivity = 0;
static uint32_t boostUntil = 0;  // while millis() < boostUntil, Wi-Fi sleep is off
static bool boosting = false;

static volatile int8_t pendingAlexa = -1;  // set from async callback, handled in loop()
static volatile int8_t pendingRelay = -1;  // 0 off, 1 on, 2 toggle
static volatile int32_t pendingTimerMin = -1;  // >0 = minutes, 0 = until the schedule's off time
static volatile bool pendingGithubCheck = false;
static volatile bool pendingGithubInstall = false;
static volatile bool pendingWifiReset = false;
static uint32_t rebootAt = 0;

static String githubStatus = "";
static String githubLatest = "";
static volatile int githubProgress = -1;  // 0-100 while installing from GitHub
static float batteryVolts = NAN;
static int lastScheduleState = -1;

// ---------------------------------------------------------------------------
// Relay
// ---------------------------------------------------------------------------
static void relayWrite(bool on) {
  digitalWrite(settings.relayPin, (on != settings.relayActiveLow) ? HIGH : LOW);
}

static void saveLastState() {
  if (settings.powerOnState != 2) return;
  File f = LittleFS.open(STATE_PATH, "w");
  if (f) {
    f.print(relayOn ? '1' : '0');
    f.close();
  }
}

static bool loadLastState() {
  File f = LittleFS.open(STATE_PATH, "r");
  if (!f) return false;
  bool on = f.read() == '1';
  f.close();
  return on;
}

static void setRelay(bool on, const char *source) {
  if (!on) timerActive = false;
  if (on && settings.pulseMs > 0) {
    // Momentary mode: close the contact briefly, then release.
    relayWrite(true);
    relayOn = true;
    pulseActive = true;
    pulseStartedAt = millis();
  } else {
    relayWrite(on);
    pulseActive = false;
    bool changed = relayOn != on;
    relayOn = on;
    if (on) relayOnAt = millis();
    if (changed) saveLastState();
  }
  if (settings.alexaEnabled) fauxmo.setState((unsigned char)0, relayOn, (unsigned char)(relayOn ? 255 : 0));
  Serial.printf("Relay %s (%s)\n", relayOn ? "ON" : "OFF", source);
}

// ---------------------------------------------------------------------------
// Battery (Wemos battery shield with the J2 "A0" jumper bridged)
// ---------------------------------------------------------------------------
static float readBattery() {
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(A0);
    delay(2);
  }
  return (sum / 8.0f) / 1023.0f * settings.batteryScale;
}

// A reading below 2.5 V almost certainly means the jumper is not fitted.
static bool batteryLooksConnected(float v) { return v > 2.5f; }

// ---------------------------------------------------------------------------
// Deep sleep
// ---------------------------------------------------------------------------
[[noreturn]] static void sleepNextChunk() {
  uint32_t chunk = rtc.sleepRemainingS;
  uint32_t maxS = (uint32_t)(ESP.deepSleepMax() / 1000000ULL * 9 / 10);
  if (maxS > MAX_SLEEP_CHUNK_S) maxS = MAX_SLEEP_CHUNK_S;
  if (chunk > maxS) chunk = maxS;
  rtc.sleepRemainingS -= chunk;
  // Keep the radio off when we only wake up to go straight back to sleep.
  bool moreToCome = rtc.sleepRemainingS > 0;
  rtc.rfDisabled = moreToCome ? 1 : 0;
  rtcSave();
  relayWrite(false);
  Serial.printf("Deep sleep %lus (%lus left after this)\n", (unsigned long)chunk, (unsigned long)rtc.sleepRemainingS);
  Serial.flush();
  ESP.deepSleep((uint64_t)chunk * 1000000ULL, moreToCome ? WAKE_RF_DISABLED : WAKE_RF_DEFAULT);
  for (;;) delay(1000);
}

[[noreturn]] static void enterDeepSleep(uint32_t seconds) {
  if (!settings.deepSleepWired) {
    // Without D0->RST the chip can't wake itself, so sleep until reset/power cycle.
    relayWrite(false);
    Serial.println("Deep sleep until reset (D0-RST not wired)");
    Serial.flush();
    ESP.deepSleep(0);
    for (;;) delay(1000);
  }
  rtc.sleepRemainingS = seconds;
  sleepNextChunk();
}

// The radio was left disabled by the last deep sleep: do a very short sleep to
// bring it back.
[[noreturn]] static void rebootWithRadio() {
  rtc.rfDisabled = 0;
  rtc.sleepRemainingS = 0;
  rtcSave();
  ESP.deepSleep(100000ULL, WAKE_RF_DEFAULT);
  for (;;) delay(1000);
}

// ---------------------------------------------------------------------------
// Time & schedule
// ---------------------------------------------------------------------------
static bool timeValid() { return time(nullptr) > 1700000000; }

static bool scheduleActive() { return settings.scheduleEnabled && settings.onMinute != settings.offMinute; }

static bool scheduleWantsOn(const tm &t) {
  int m = t.tm_hour * 60 + t.tm_min;
  int on = settings.onMinute, off = settings.offMinute;
  return on < off ? (m >= on && m < off) : (m >= on || m < off);
}

static int32_t secondsUntilOn(const tm &t) {
  int32_t nowS = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
  int32_t d = (int32_t)settings.onMinute * 60 - nowS;
  if (d <= 0) d += 86400;
  return d;
}

static void handleSchedule() {
  if (!scheduleActive() || !timeValid()) return;
  time_t now = time(nullptr);
  tm t;
  localtime_r(&now, &t);
  int want = scheduleWantsOn(t) ? 1 : 0;
  // Act only on changes, so a manual override lasts until the next on/off time.
  if (want != lastScheduleState) {
    lastScheduleState = want;
    if (settings.pulseMs == 0) setRelay(want == 1, "schedule");
  }

  // Deep sleep through the "off" part of the schedule.
  if (settings.sleepWhenOff && settings.deepSleepWired && !want && !relayOn && !boosting &&
      millis() - lastActivity > IDLE_BEFORE_SLEEP_MS) {
    int32_t s = secondsUntilOn(t);
    if (s > 15 * 60) {
      // The deep-sleep timer can drift by a few %: aim early, then top up.
      uint32_t sleepS = (uint32_t)(s * 0.95f) - 60;
      enterDeepSleep(sleepS);
    }
  }
}

// minutes > 0: run for that long. minutes == 0: run until the schedule's off time.
static void startTimer(int32_t minutes) {
  uint32_t seconds;
  timerUntilSchedule = minutes == 0;
  if (timerUntilSchedule) {
    if (!timeValid()) return;
    time_t now = time(nullptr);
    tm t;
    localtime_r(&now, &t);
    int32_t nowS = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
    int32_t d = (int32_t)settings.offMinute * 60 - nowS;
    if (d <= 0) d += 86400;
    seconds = d;
  } else {
    seconds = (uint32_t)minutes * 60;
  }
  timerMinutes = timerUntilSchedule ? 0 : minutes;
  timerStartedAt = millis();
  timerDurationMs = seconds * 1000UL;
  timerActive = true;
}

// ---------------------------------------------------------------------------
// Wi-Fi power mode
// ---------------------------------------------------------------------------
static void applyPowerMode() {
  bool boost = (int32_t)(boostUntil - millis()) > 0;
  boosting = boost;
  if (boost || settings.powerMode == 0) {
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
  } else if (settings.powerMode == 1) {
    WiFi.setSleepMode(WIFI_MODEM_SLEEP);
  } else {
    // Light sleep: CPU and radio doze between router beacons (DTIM). Wakes for
    // incoming packets, so the web UI and Alexa keep working, just a touch slower.
    WiFi.setSleepMode(WIFI_LIGHT_SLEEP, 3);
  }
}

static void boostFor(uint32_t ms) {
  boostUntil = millis() + ms;
  applyPowerMode();
}

// ---------------------------------------------------------------------------
// GitHub self-update (downloads the latest release asset)
// ---------------------------------------------------------------------------
static String githubAssetUrl(const char *file) {
  return String("https://github.com/") + GITHUB_REPO + "/releases/latest/download/" + file;
}

static void githubCheck() {
  BearSSL::WiFiClientSecure client;
  client.setInsecure();  // see README: no certificate pinning (GitHub rotates certs)
  HTTPClient http;
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  githubLatest = "";
  if (!http.begin(client, githubAssetUrl("version.txt"))) {
    githubStatus = "Could not start request";
    return;
  }
  int code = http.GET();
  if (code == 200) {
    githubLatest = http.getString();
    githubLatest.trim();
    githubStatus = githubLatest == FW_VERSION ? String("Up to date") : "Update available: " + githubLatest;
  } else {
    githubStatus = "Check failed (HTTP " + String(code) + ")";
  }
  http.end();
}

static void githubInstall() {
  githubStatus = "Downloading…";
  BearSSL::WiFiClientSecure client;
  client.setInsecure();
  ESPhttpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  ESPhttpUpdate.rebootOnUpdate(true);
  githubProgress = 0;
  ESPhttpUpdate.onProgress([](int cur, int total) { githubProgress = total > 0 ? (int)((int64_t)cur * 100 / total) : 0; });
  t_httpUpdate_return r = ESPhttpUpdate.update(client, githubAssetUrl("firmware.bin"));
  if (r == HTTP_UPDATE_FAILED) {
    githubStatus = "Update failed: " + ESPhttpUpdate.getLastErrorString();
    githubProgress = -1;
  } else if (r == HTTP_UPDATE_NO_UPDATES) {
    githubStatus = "No update";
    githubProgress = -1;
  }
}

// ---------------------------------------------------------------------------
// Web server
// ---------------------------------------------------------------------------
static bool checkAuth(AsyncWebServerRequest *r) {
  lastActivity = millis();
  if (!settings.password[0]) return true;
  if (r->authenticate("admin", settings.password)) return true;
  r->requestAuthentication("D1 Smart Relay", false);
  return false;
}

static String param(AsyncWebServerRequest *r, const char *name, const String &def = String()) {
  if (r->hasParam(name, true)) return r->getParam(name, true)->value();
  if (r->hasParam(name)) return r->getParam(name)->value();
  return def;
}

static bool paramBool(AsyncWebServerRequest *r, const char *name, bool def) {
  if (!r->hasParam(name, true)) return def;
  String v = r->getParam(name, true)->value();
  return v == "1" || v == "true" || v == "on";
}

static String jsonEscape(const String &s) {
  String o;
  o.reserve(s.length() + 4);
  for (char c : s) {
    if (c == '"' || c == '\\') {
      o += '\\';
      o += c;
    } else if ((uint8_t)c < 0x20) {
      o += ' ';
    } else {
      o += c;
    }
  }
  return o;
}

static String statusJson() {
  char timeStr[24] = "";
  if (timeValid()) {
    time_t now = time(nullptr);
    tm t;
    localtime_r(&now, &t);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", &t);
  }
  String j = "{";
  j += "\"relay\":" + String(relayOn ? "true" : "false");
  j += ",\"name\":\"" + jsonEscape(settings.deviceName) + "\"";
  j += ",\"host\":\"" + hostName + "\"";
  j += ",\"version\":\"" FW_VERSION "\"";
  j += ",\"repo\":\"" GITHUB_REPO "\"";
  j += ",\"uptime\":" + String(millis() / 1000);
  j += ",\"rssi\":" + String(WiFi.RSSI());
  j += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  j += ",\"time\":\"" + String(timeStr) + "\"";
  // battery: volts when the J2 (A0) jumper is fitted, else null. batteryRaw: what A0 reads, for diagnosis.
  bool batOk = !isnan(batteryVolts) && batteryLooksConnected(batteryVolts);
  j += ",\"battery\":" + (batOk ? String(batteryVolts, 2) : String("null"));
  j += ",\"batteryRaw\":" + (isnan(batteryVolts) ? String("null") : String(batteryVolts, 2));
  j += ",\"batteryCutoff\":" + String(settings.batteryMonitor ? "true" : "false");
  j += ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"boost\":" + String(boosting ? (boostUntil - millis()) / 1000 : 0);
  j += ",\"github\":\"" + jsonEscape(githubStatus) + "\"";
  j += ",\"ghProgress\":" + String(githubProgress);
  j += ",\"ghEnabled\":" + String(settings.githubUpdates ? "true" : "false");
  j += ",\"alexa\":" + String(settings.alexaEnabled ? "true" : "false");
  j += ",\"powerMode\":" + String(settings.powerMode);
  j += ",\"pulseMs\":" + String(settings.pulseMs);
  // Seconds the relay has been on (for "On since 16:30").
  j += ",\"onFor\":" + String(relayOn && !pulseActive ? (millis() - relayOnAt) / 1000 : 0);
  uint32_t left = 0;
  if (timerActive) {
    uint32_t done = millis() - timerStartedAt;
    left = done < timerDurationMs ? (timerDurationMs - done + 999) / 1000 : 0;
  }
  j += ",\"timer\":{\"active\":" + String(timerActive ? "true" : "false") + ",\"left\":" + String(left) +
       ",\"min\":" + String(timerMinutes) + ",\"sched\":" + String(timerUntilSchedule ? "true" : "false") + "}";
  int nowMin = -1;
  if (timeValid()) {
    time_t now = time(nullptr);
    tm t;
    localtime_r(&now, &t);
    nowMin = t.tm_hour * 60 + t.tm_min;
  }
  j += ",\"sched\":{\"enabled\":" + String(scheduleActive() ? "true" : "false") + ",\"on\":" + String(settings.onMinute) +
       ",\"off\":" + String(settings.offMinute) + ",\"now\":" + String(nowMin) +
       ",\"sleep\":" + String(settings.sleepWhenOff && settings.deepSleepWired ? "true" : "false") + "}";
  j += "}";
  return j;
}

static String configJson() {
  const Settings &s = settings;
  String j = "{";
  j += "\"deviceName\":\"" + jsonEscape(s.deviceName) + "\"";
  j += ",\"hasPassword\":" + String(s.password[0] ? "true" : "false");
  j += ",\"relayPin\":" + String(s.relayPin);
  j += ",\"relayActiveLow\":" + String(s.relayActiveLow ? "true" : "false");
  j += ",\"powerOnState\":" + String(s.powerOnState);
  j += ",\"pulseMs\":" + String(s.pulseMs);
  j += ",\"autoOffMin\":" + String(s.autoOffMin);
  j += ",\"scheduleEnabled\":" + String(s.scheduleEnabled ? "true" : "false");
  j += ",\"onMinute\":" + String(s.onMinute);
  j += ",\"offMinute\":" + String(s.offMinute);
  j += ",\"tz\":\"" + jsonEscape(s.tz) + "\"";
  j += ",\"powerMode\":" + String(s.powerMode);
  j += ",\"txPowerDbm\":" + String(s.txPowerDbm, 1);
  j += ",\"deepSleepWired\":" + String(s.deepSleepWired ? "true" : "false");
  j += ",\"sleepWhenOff\":" + String(s.sleepWhenOff ? "true" : "false");
  j += ",\"batteryMonitor\":" + String(s.batteryMonitor ? "true" : "false");
  j += ",\"batteryScale\":" + String(s.batteryScale, 3);
  j += ",\"batteryCutoff\":" + String(s.batteryCutoff, 2);
  j += ",\"alexaEnabled\":" + String(s.alexaEnabled ? "true" : "false");
  j += ",\"githubUpdates\":" + String(s.githubUpdates ? "true" : "false");
  j += "}";
  return j;
}

static void copyParam(AsyncWebServerRequest *r, const char *name, char *dst, size_t len) {
  if (!r->hasParam(name, true)) return;
  String v = r->getParam(name, true)->value();
  strncpy(dst, v.c_str(), len - 1);
  dst[len - 1] = '\0';
}

static void handleConfigPost(AsyncWebServerRequest *r) {
  Settings &s = settings;
  copyParam(r, "deviceName", s.deviceName, sizeof(s.deviceName));
  // A blank password field means "keep the current one".
  if (param(r, "password").length()) copyParam(r, "password", s.password, sizeof(s.password));
  if (paramBool(r, "clearPassword", false)) s.password[0] = '\0';
  if (r->hasParam("relayPin", true)) {
    int pin = param(r, "relayPin").toInt();
    // Allow only pins that are safe to drive on a D1 mini.
    if (pin == 4 || pin == 5 || pin == 12 || pin == 13 || pin == 14 || pin == 16) s.relayPin = pin;
  }
  s.relayActiveLow = paramBool(r, "relayActiveLow", s.relayActiveLow);
  if (r->hasParam("powerOnState", true)) s.powerOnState = constrain(param(r, "powerOnState").toInt(), 0, 2);
  if (r->hasParam("pulseMs", true)) s.pulseMs = constrain(param(r, "pulseMs").toInt(), 0, 60000);
  if (r->hasParam("autoOffMin", true)) s.autoOffMin = constrain(param(r, "autoOffMin").toInt(), 0, 1440);
  s.scheduleEnabled = paramBool(r, "scheduleEnabled", s.scheduleEnabled);
  if (r->hasParam("onMinute", true)) s.onMinute = constrain(param(r, "onMinute").toInt(), 0, 1439);
  if (r->hasParam("offMinute", true)) s.offMinute = constrain(param(r, "offMinute").toInt(), 0, 1439);
  copyParam(r, "tz", s.tz, sizeof(s.tz));
  if (r->hasParam("powerMode", true)) s.powerMode = constrain(param(r, "powerMode").toInt(), 0, 2);
  if (r->hasParam("txPowerDbm", true)) s.txPowerDbm = constrain(param(r, "txPowerDbm").toFloat(), 0.0f, 20.5f);
  s.deepSleepWired = paramBool(r, "deepSleepWired", s.deepSleepWired);
  s.sleepWhenOff = paramBool(r, "sleepWhenOff", s.sleepWhenOff);
  s.batteryMonitor = paramBool(r, "batteryMonitor", s.batteryMonitor);
  if (r->hasParam("batteryScale", true)) s.batteryScale = constrain(param(r, "batteryScale").toFloat(), 1.0f, 10.0f);
  if (r->hasParam("batteryCutoff", true)) s.batteryCutoff = constrain(param(r, "batteryCutoff").toFloat(), 2.8f, 4.0f);
  s.alexaEnabled = paramBool(r, "alexaEnabled", s.alexaEnabled);
  s.githubUpdates = paramBool(r, "githubUpdates", s.githubUpdates);

  bool ok = saveSettings();
  r->send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true,\"restarting\":true}" : "{\"ok\":false}");
  // Simplest way to apply pin, name, Alexa and Wi-Fi changes consistently.
  if (ok) rebootAt = millis() + 1500;
}

static void setupWeb() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    AsyncWebServerResponse *res =
        r->beginResponse(200, "text/html", reinterpret_cast<const uint8_t *>(INDEX_HTML), strlen_P(INDEX_HTML));
    r->send(res);
  });

  // Home-screen icon + manifest. Public on purpose: phones fetch these without credentials.
  auto icon = [](const uint8_t *data, size_t len) {
    return [data, len](AsyncWebServerRequest *r) {
      AsyncWebServerResponse *res = r->beginResponse(200, "image/png", data, len);
      res->addHeader("Cache-Control", "max-age=604800");
      r->send(res);
    };
  };
  server.on("/icon-180.png", HTTP_GET, icon(ICON_180, sizeof(ICON_180)));
  server.on("/apple-touch-icon.png", HTTP_GET, icon(ICON_180, sizeof(ICON_180)));
  server.on("/icon-192.png", HTTP_GET, icon(ICON_192, sizeof(ICON_192)));
  server.on("/icon-512.png", HTTP_GET, icon(ICON_512, sizeof(ICON_512)));
  server.on("/manifest.webmanifest", HTTP_GET, [](AsyncWebServerRequest *r) {
    String name = jsonEscape(settings.deviceName);
    String m = "{\"name\":\"" + name + "\",\"short_name\":\"" + name +
               "\",\"start_url\":\"/\",\"display\":\"standalone\",\"background_color\":\"#0F1115\","
               "\"theme_color\":\"#0F1115\",\"icons\":["
               "{\"src\":\"/icon-192.png\",\"sizes\":\"192x192\",\"type\":\"image/png\",\"purpose\":\"any maskable\"},"
               "{\"src\":\"/icon-512.png\",\"sizes\":\"512x512\",\"type\":\"image/png\",\"purpose\":\"any maskable\"}]}";
    r->send(200, "application/manifest+json", m);
  });

  server.on("/rest/status", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    r->send(200, "application/json", statusJson());
  });

  server.on("/rest/relay", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    String st = param(r, "state", "toggle");
    // Optional timer: minutes=N (1-1440), or until=schedule (off at the schedule's off time).
    if (st == "on" && param(r, "until") == "schedule") {
      pendingTimerMin = 0;
    } else if (st == "on" && param(r, "minutes").length()) {
      pendingTimerMin = constrain(param(r, "minutes").toInt(), 1, 1440);
    }
    pendingRelay = st == "on" ? 1 : st == "off" ? 0 : 2;
    r->send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/rest/config", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    r->send(200, "application/json", configJson());
  });

  server.on("/rest/config", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    handleConfigPost(r);
  });

  server.on("/rest/pair", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    boostUntil = millis() + BOOST_AFTER_BOOT_MS;
    r->send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/rest/github", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    if (!settings.githubUpdates) {
      r->send(403, "application/json", "{\"ok\":false,\"error\":\"GitHub updates disabled\"}");
      return;
    }
    if (param(r, "action") == "install") {
      pendingGithubInstall = true;
    } else {
      pendingGithubCheck = true;
    }
    githubStatus = "Working…";
    r->send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/rest/reboot", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    r->send(200, "application/json", "{\"ok\":true}");
    rebootAt = millis() + 500;
  });

  server.on("/rest/wifi-reset", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!checkAuth(r)) return;
    r->send(200, "application/json", "{\"ok\":true}");
    pendingWifiReset = true;
  });

  // Firmware upload from the browser (.bin built by PlatformIO / GitHub release).
  server.on(
      "/update", HTTP_POST,
      [](AsyncWebServerRequest *r) {
        if (!checkAuth(r)) return;
        bool ok = !Update.hasError();
        AsyncWebServerResponse *res = r->beginResponse(ok ? 200 : 500, "text/plain", ok ? "OK, restarting" : "Update failed");
        res->addHeader("Connection", "close");
        r->send(res);
        if (ok) rebootAt = millis() + 1000;
      },
      [](AsyncWebServerRequest *r, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
        if (settings.password[0] && !r->authenticate("admin", settings.password)) return;
        if (index == 0) {
          lastActivity = millis();
          boostUntil = millis() + 10UL * 60UL * 1000UL;  // loop() turns Wi-Fi sleep off
          Update.runAsync(true);
          uint32_t maxSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
          if (!Update.begin(maxSpace, U_FLASH)) Update.printError(Serial);
        }
        if (!Update.hasError() && Update.write(data, len) != len) Update.printError(Serial);
        if (final && !Update.end(true)) Update.printError(Serial);
      });

  // Everything else may be Alexa talking to the Hue emulation.
  server.onRequestBody([](AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total) {
    String body;
    body.reserve(len);
    for (size_t i = 0; i < len; i++) body += (char)data[i];
    if (settings.alexaEnabled && fauxmo.process(r->client(), r->method() == HTTP_GET, r->url(), body)) return;
  });
  server.onNotFound([](AsyncWebServerRequest *r) {
    String body = r->hasParam("body", true) ? r->getParam("body", true)->value() : String();
    if (settings.alexaEnabled && fauxmo.process(r->client(), r->method() == HTTP_GET, r->url(), body)) return;
    r->send(404, "text/plain", "Not found");
  });

  server.begin();
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------
static String slugify(const char *s) {
  String o;
  for (const char *p = s; *p && o.length() < 24; p++) {
    char c = tolower(*p);
    if (isalnum(c)) {
      o += c;
    } else if (o.length() && o[o.length() - 1] != '-') {
      o += '-';
    }
  }
  while (o.endsWith("-")) o.remove(o.length() - 1);
  return o.length() ? o : String("d1-relay");
}

static void connectWifi() {
  // Setup hotspot gives up after 5 min to save battery.
  if (!wifiConnectOrPortal(hostName, 300)) {
    Serial.println("No Wi-Fi; retrying later");
    if (settings.deepSleepWired) {
      rtc.lowBattery = 0;
      enterDeepSleep(15 * 60);
    }
    ESP.restart();
  }
  Serial.printf("Wi-Fi connected: %s\n", WiFi.localIP().toString().c_str());
}

static void setupOta() {
  ArduinoOTA.setHostname(hostName.c_str());
  if (settings.password[0]) ArduinoOTA.setPassword(settings.password);
  ArduinoOTA.onStart([]() {
    boostUntil = millis() + 10UL * 60UL * 1000UL;
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
  });
  ArduinoOTA.begin();  // also starts mDNS (http://<host>.local)
  MDNS.addService("http", "tcp", 80);
}

static void setupAlexa() {
  if (!settings.alexaEnabled) return;
  fauxmo.createServer(false);  // share our web server on port 80 (newer Echo devices need port 80)
  fauxmo.setPort(80);
  fauxmo.enable(true);
  fauxmo.addDevice(settings.deviceName);
  fauxmo.onSetState([](unsigned char id, const char *name, bool state, unsigned char value) {
    pendingAlexa = state ? 1 : 0;
  });
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.printf("D1 Smart Relay %s\n", FW_VERSION);

  LittleFS.begin();  // formats automatically on first boot
  loadSettings();

  pinMode(settings.relayPin, OUTPUT);
  relayWrite(false);

  // 1) Part-way through a long deep sleep? Go straight back to sleep, radio off.
  rtcLoad();
  if (rtc.sleepRemainingS > 0 && ESP.getResetInfoPtr()->reason == REASON_DEEP_SLEEP_AWAKE) sleepNextChunk();
  rtc.sleepRemainingS = 0;

  // 2) Read the battery on A0 (always, for the UI) and, if the cut-off is on,
  //    protect the 18650 from over-discharge.
  batteryVolts = readBattery();
  if (settings.batteryMonitor) {
    float v = batteryVolts;
    float threshold = settings.batteryCutoff + (rtc.lowBattery ? 0.15f : 0.0f);  // hysteresis
    if (batteryLooksConnected(v) && v < threshold) {
      Serial.printf("Battery low (%.2f V)\n", v);
      rtc.lowBattery = 1;
      enterDeepSleep(LOW_BATTERY_RECHECK_S);
    }
  }
  rtc.lowBattery = 0;

  // 3) The last sleep left the radio off but now we need it.
  if (rtc.rfDisabled) rebootWithRadio();
  rtcSave();

  // 4) Initial relay state.
  bool initial = settings.powerOnState == 1 || (settings.powerOnState == 2 && loadLastState());
  relayWrite(initial);
  relayOn = initial;
  if (initial) relayOnAt = millis();

  hostName = slugify(settings.deviceName);
  connectWifi();
  WiFi.setOutputPower(settings.txPowerDbm);
  configTime(settings.tz, "pool.ntp.org", "time.google.com");

  setupOta();
  setupAlexa();
  setupWeb();
  if (settings.alexaEnabled) fauxmo.setState((unsigned char)0, relayOn, (unsigned char)(relayOn ? 255 : 0));

  lastActivity = millis();
  boostFor(BOOST_AFTER_BOOT_MS);  // full speed for a few minutes so Alexa discovery works
}

// ---------------------------------------------------------------------------
// Loop
// ---------------------------------------------------------------------------
void loop() {
  ArduinoOTA.handle();
  MDNS.update();
  if (settings.alexaEnabled) fauxmo.handle();

  if (pendingAlexa >= 0) {
    setRelay(pendingAlexa == 1, "alexa");
    pendingAlexa = -1;
  }
  if (pendingRelay >= 0) {
    bool on = pendingRelay == 2 ? !relayOn : pendingRelay == 1;
    int32_t timerMin = pendingTimerMin;
    pendingRelay = -1;
    pendingTimerMin = -1;
    setRelay(on, "web");
    timerActive = false;
    if (on && timerMin >= 0 && settings.pulseMs == 0) startTimer(timerMin);
  }

  // Momentary (pulse) mode.
  if (pulseActive && millis() - pulseStartedAt >= settings.pulseMs) {
    pulseActive = false;
    relayWrite(false);
    relayOn = false;
    if (settings.alexaEnabled) fauxmo.setState((unsigned char)0, false, (unsigned char)0);
  }

  // "On for N minutes" timer.
  if (timerActive && relayOn && millis() - timerStartedAt >= timerDurationMs) {
    setRelay(false, "timer");
  }

  // Auto-off timer.
  if (relayOn && !pulseActive && settings.autoOffMin > 0 && millis() - relayOnAt >= settings.autoOffMin * 60000UL) {
    setRelay(false, "auto-off");
  }

  static uint32_t lastSecond = 0;
  if (millis() - lastSecond >= 1000) {
    lastSecond = millis();
    handleSchedule();
    bool shouldBoost = (int32_t)(boostUntil - millis()) > 0;
    if (shouldBoost != boosting) applyPowerMode();
  }

  // Battery reading once a minute (ADC reads can upset Wi-Fi if done too often).
  static uint32_t lastBattery = 0;
  if (millis() - lastBattery >= 60000) {
    lastBattery = millis();
    float v = readBattery();
    batteryVolts = v;
    if (settings.batteryMonitor && batteryLooksConnected(v) && v < settings.batteryCutoff) {
      setRelay(false, "low battery");
      rtc.lowBattery = 1;
      enterDeepSleep(LOW_BATTERY_RECHECK_S);
    }
  }

  if (pendingGithubCheck) {
    pendingGithubCheck = false;
    githubCheck();
  }
  if (pendingGithubInstall) {
    pendingGithubInstall = false;
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    githubInstall();
    applyPowerMode();
  }
  if (pendingWifiReset) {
    pendingWifiReset = false;
    delay(200);
    wifiForget();
    ESP.restart();
  }
  if (rebootAt && (int32_t)(millis() - rebootAt) >= 0) ESP.restart();

  // delay() lets the SDK drop into light sleep between beacons.
  delay(boosting || settings.powerMode == 0 ? 5 : 100);
}
