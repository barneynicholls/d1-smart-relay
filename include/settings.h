// Persistent settings stored as JSON in LittleFS (/config.json).
#pragma once
#include <Arduino.h>

struct Settings {
  // --- Identity -----------------------------------------------------------
  char deviceName[33] = "Christmas Lights";  // also the Alexa device name
  char password[33] = "";                    // web UI + OTA password (user "admin"); empty = open

  // --- Relay --------------------------------------------------------------
  uint8_t relayPin = 12;        // GPIO12 = D6 on a Wemos D1 mini
  bool relayActiveLow = false;  // true if your relay module switches on with a LOW signal
  uint8_t powerOnState = 0;     // 0 = off, 1 = on, 2 = restore last state
  uint32_t pulseMs = 0;         // >0 = momentary mode: "on" closes relay for this long (garage doors, bells…)
  uint16_t autoOffMin = 0;      // >0 = switch off automatically this many minutes after switching on

  // --- Schedule -----------------------------------------------------------
  bool scheduleEnabled = false;
  uint16_t onMinute = 16 * 60 + 30;  // minutes after midnight, local time
  uint16_t offMinute = 23 * 60;
  char tz[48] = "GMT0BST,M3.5.0/1,M10.5.0";  // POSIX TZ string (default: UK)

  // --- Power --------------------------------------------------------------
  uint8_t powerMode = 2;        // 0 = performance (no sleep), 1 = modem sleep, 2 = light sleep
  float txPowerDbm = 14.0f;     // 0 – 20.5 dBm; lower saves a little power per transmission
  bool deepSleepWired = false;  // D0 (GPIO16) is connected to RST, so timed deep sleep can wake up
  bool sleepWhenOff = false;    // deep sleep through the scheduled "off" period (needs deepSleepWired)

  // --- Battery (Wemos battery shield, J2 "A0" jumper soldered) -----------
  // The voltage on A0 is always read and shown. This switches the low-battery
  // cut-off; it does nothing until the jumper is fitted (A0 then reads > 2.5 V).
  bool batteryMonitor = true;
  float batteryScale = 4.5f;     // volts at ADC full scale (130k shield resistor + D1 mini 220k/100k divider)
  float batteryCutoff = 3.30f;   // below this the relay is switched off and the board sleeps

  // --- Integrations -------------------------------------------------------
  bool alexaEnabled = true;
  bool githubUpdates = true;
};

extern Settings settings;

bool loadSettings();
bool saveSettings();
