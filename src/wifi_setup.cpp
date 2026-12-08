#include "wifi_setup.h"

#include <ESP8266WiFi.h>
#include <WiFiManager.h>

bool wifiConnectOrPortal(const String &hostName, uint16_t portalTimeoutS) {
  WiFi.mode(WIFI_STA);
  WiFi.hostname(hostName);

  WiFiManager wm;
  wm.setConfigPortalTimeout(portalTimeoutS);
  wm.setConnectTimeout(20);
  wm.setHostname(hostName.c_str());
  wm.setTitle("D1 Smart Relay");
  return wm.autoConnect("D1-Relay-Setup");
}

void wifiForget() {
  WiFiManager wm;
  wm.resetSettings();
}
