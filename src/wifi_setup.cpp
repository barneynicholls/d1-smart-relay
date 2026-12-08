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

  static bool portalSaved;
  portalSaved = false;
  wm.setSaveConfigCallback([]() { portalSaved = true; });

  bool ok = wm.autoConnect("D1-Relay-Setup");
  if (ok && portalSaved) {
    // The portal's closed connections leave port 80 in TIME_WAIT, and
    // ESPAsyncTCP binds without SO_REUSEADDR, so our web server would silently
    // fail to listen. Credentials are saved; a clean reboot sidesteps it.
    delay(500);
    ESP.restart();
  }
  return ok;
}

void wifiForget() {
  WiFiManager wm;
  wm.resetSettings();
}
