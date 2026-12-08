// Wi-Fi provisioning (WiFiManager captive portal).
// Kept in its own file: WiFiManager pulls in ESP8266WebServer, whose HTTP_GET/
// HTTP_POST names clash with ESPAsyncWebServer if both are in one file.
#pragma once
#include <Arduino.h>

// Connects using saved credentials, or opens the "D1-Relay-Setup" hotspot for
// portalTimeoutS seconds. Returns true once connected.
bool wifiConnectOrPortal(const String &hostName, uint16_t portalTimeoutS);

// Forgets the saved Wi-Fi network.
void wifiForget();
