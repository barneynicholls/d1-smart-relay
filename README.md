# D1 Smart Relay

Battery-friendly Wi-Fi relay controller for a **Wemos D1 mini** with a **battery shield** (18650) and a relay on **D6**.
It was built to switch Christmas lights but works for anything a relay can switch.

- 📱 **Phone control** with a web page served by the device (`http://christmas-lights.local`, or its IP address), plus a home-screen icon
- ⏲️ **Timer buttons**: on for 1 h / 2 h, or until the schedule's off time
- 🗣️ **Alexa** with no skill or cloud account: it appears as a smart light on your local network
- ⏰ **Schedule** (e.g. on 16:30, off 23:00) with automatic daylight-saving time
- 🔋 **Power saving**: Wi-Fi light sleep, 80 MHz CPU, lower TX power, optional deep sleep through the “off” hours, low-battery cut-off
- 🔄 **Updates over Wi-Fi**: one tap from GitHub releases, upload a `.bin` in the browser, or `pio run -e ota -t upload`
- ⚡ **Flash from the browser** using the GitHub Pages web flasher (no software to install)
- 🔧 **Reusable**: choose the pin, active-low modules, momentary/pulse mode (garage doors), auto-off timer, power-on state

> **Bluetooth?** The D1 mini's ESP8266 chip has no Bluetooth, so phone control is over Wi-Fi.
> If you need Bluetooth later, the **LOLIN C3 mini** (ESP32-C3) has the same footprint and shields. This code would need porting to it.

---

## 1. Hardware

```
 18650 ──► Battery shield ──► D1 mini (5V / 3V3 / GND via headers)
                                   │
                         D6 ───────┴──► Relay IN
                         5V ──────────► Relay VCC
                         GND ─────────► Relay GND
                                         Relay COM / NO ──► lights (switched side)

 Optional (power saving):
   D0 ──► RST          wire or solder bridge, lets the board wake itself from deep sleep
   Battery shield J2 "A0" jumper bridged   lets the board read the battery voltage
```

| Item | Notes |
|---|---|
| Relay on **D6** (GPIO12) | Safe at boot. Use **Settings → Relay → Active LOW** if your module turns on when the pin is LOW (most opto-isolated blue modules with an `IN` pin). |
| **D0 → RST** | Needed only for *timed* deep sleep. Some D1 mini versions have a `SLEEP` solder jumper that does this. Without it the board can still deep-sleep, but only a reset or power cycle wakes it. |
| **J2 / A0** on the battery shield | Solder this jumper closed: it connects the battery to A0 through a 130 kΩ resistor. A0 is always read, and the battery tile shows the charge once the jumper is fitted. Until then it says the jumper isn't bridged. If the voltage reads wrong, adjust **Battery scale** under Settings › Advanced. |

### Using a MOSFET instead of the relay (DC lights)

For a DC LED string, such as 6 V at 0.5–0.7 A, a logic-level MOSFET is silent, has no coil to power, and saves the relay's ~70–90 mA while the lights are on.

![MOSFET breadboard wiring](docs/mosfet-breadboard.png)

| Part | Value | Why |
|---|---|---|
| Q1 | **IRLZ44N** or **IRLB8721** (TO-220) | Logic-level: switches fully on from the D1 mini's 3.3 V output. At 0.7 A it runs barely warm, so no heatsink is needed. |
| R1 | 100 Ω, D6 → gate | Limits the current spike when the gate charges |
| R2 | 10 kΩ, gate → GND | Holds the MOSFET off while D6 floats: at boot, during flashing and in deep sleep |

The MOSFET switches the string's **negative** lead (low-side switching). The string's + lead goes straight to +6 V.
The 6 V supply's 0 V **must** be connected to the D1 mini's G pin. Never connect +6 V to the D1 mini.
Firmware settings stay the same: pin **D6**, **Active LOW unticked**, pulse 0.
LED strings don't need a flyback diode. If you later switch a motor or solenoid, add one (e.g. 1N5819) across the load.

⚠️ **Mains safety:** if the lights run on mains voltage, use a relay module rated for it, keep mains wiring in an enclosure, and never work on it while it is plugged in.

---

## 2. Install the firmware

### Easiest: the web flasher (Chrome or Edge on a computer)
1. Open **https://barneynicholls.github.io/d1-smart-relay/**
2. Plug in the D1 mini by USB, click **Connect**, pick the port, and tick **erase** on the first install.

### Or with PlatformIO
```bash
pio run -t upload
```

### First-time Wi-Fi setup
1. On your phone, join the Wi-Fi network **`D1-Relay-Setup`**. A setup page opens; if it doesn't, browse to `192.168.4.1`.
2. Choose your home Wi-Fi and enter its password.
3. Open **`http://christmas-lights.local`**, or find the device's IP address in your router. The address follows the device name, so it changes if you rename the device.
4. Add it to your phone's home screen to get an app icon that opens full screen:
   *iPhone (Safari):* Share › **Add to Home Screen**. *Android (Chrome):* ⋮ › **Add to Home screen**.

The setup hotspot closes after 5 minutes to save battery, then the board restarts and tries again.

---

## 3. Alexa

1. Make sure the D1 mini and your Echo are on the same Wi-Fi network.
2. Say **“Alexa, discover devices”** within 3 minutes of the D1 starting up. If you miss that window, tap **Alexa pairing mode** in the web page (*Firmware & tools*).
3. Say “Alexa, turn on Christmas Lights”. The name is whatever you set as **Name** in Settings.

This works by emulating a Philips Hue bulb on port 80 (the [fauxmoESP](https://github.com/vintlabs/fauxmoESP) library), entirely on your local network.
Light sleep can occasionally delay discovery packets, which is why the device stays fully awake while pairing.

**Google Home / Home Assistant:** use the REST API below. For example, Home Assistant's `rest_command` or `switch.rest` can call `/rest/relay`.

---

## 4. Power saving: what it does and what to expect

| Mode | What happens | Typical draw* |
|---|---|---|
| Always on | Radio awake all the time | ~70–80 mA |
| Modem sleep | Radio dozes between beacons, CPU awake | ~15–25 mA |
| **Light sleep** (default) | CPU and radio doze between beacons; still reachable | ~5–15 mA |
| Deep sleep (scheduled “off”) | Everything off except the RTC; unreachable | well under 1 mA for the ESP8266; the D1 mini's regulator, USB chip and the battery shield's booster add some |
| **Relay coil while ON** | Not something the firmware can change | **~70–90 mA** |

\*Rough figures for an ESP8266. They depend heavily on your router's DTIM interval and on the battery shield's boost converter, so measure your own setup.

**The relay coil is usually the biggest drain.** While the lights are on, a typical 5 V relay uses more than the whole ESP8266 in light sleep. Ideas:
- If the lights are **low-voltage DC** (battery or USB LED strings), replace the relay with a **logic-level MOSFET** module. It uses almost nothing to stay on.
- For mains loads, a **latching relay** or a low-power **SSR** avoids holding a coil on.

**Getting the most from deep sleep:** wire **D0 → RST**, enable the schedule, then tick **D0 is wired to RST** and **Deep sleep while scheduled off**.
Once the “off” time has passed and nobody has used the web page for 5 minutes, the board sleeps until just before the next “on” time.
It wakes briefly every ~3 hours with the radio off (an ESP8266 limit) and goes straight back to sleep.
While asleep it **cannot be reached** by the web page or Alexa. To wake it early, remove power for a moment.

**Low battery:** with the low-battery cut-off on (the default) and the J2 jumper fitted, the relay switches off and the board sleeps once the cell falls below the cut-off (default 3.30 V).
It checks again every hour, or stays asleep until reset if D0→RST isn't wired, and resumes once the cell has recovered (charging via the shield's USB).

Other savings already built in: 80 MHz CPU, reduced Wi-Fi transmit power (adjustable), and no busy loops.
A **static IP** and a router DTIM of 3 can cut idle current further.

---

## 5. Updating over Wi-Fi

- **From GitHub** (easiest): web page → *Firmware & tools* → **Check GitHub** → **Install latest**. The device downloads `firmware.bin` from this repo's latest release.
- **Upload a file**: pick a `firmware.bin` in the same section and tap **Upload .bin**.
- **From PlatformIO**: `pio run -e ota -t upload`. Set `upload_port` in `platformio.ini` to the device's address, and add `--auth=` if you set a password.

> Security note: the ESP8266 doesn't check GitHub's TLS certificate, to keep memory free and to survive GitHub's certificate changes.
> On an untrusted network you can turn off **Allow updates from GitHub** and use the upload option instead.
> Set a **password** in Settings: it protects the web page, uploads and PlatformIO OTA.

---

## 6. Releasing a new version

Releases are automatic. Every push to `main` makes GitHub Actions:

1. Build the firmware.
2. Number it: the `VERSION` file holds the major.minor number (e.g. `1.1`), and each push adds the next patch number, giving `v1.1.0`, `v1.1.1` and so on.
3. Publish a GitHub release with `firmware.bin` and `version.txt`. Devices then show **Install v1.1.x** on their Device tab.
4. Redeploy the web flasher to GitHub Pages.

To start a new minor or major version, change `VERSION` (e.g. to `1.2`). To push without releasing, put `[skip release]` in the first line of the commit message. Pull requests are only built.

One-time setup: **Settings → Pages → Source: GitHub Actions**.

---

## 7. REST API

Every endpoint uses HTTP Basic auth (user `admin`) once a password is set.

| Method | Path | Params | |
|---|---|---|---|
| GET | `/rest/status` | | state, battery, time, version, Wi-Fi… |
| POST | `/rest/relay` | `state=on\|off\|toggle`, optional `minutes=N` or `until=schedule` | switch the relay, optionally with a timer |
| GET / POST | `/rest/config` | settings fields | read / save settings (saving restarts the device) |
| POST | `/rest/pair` | | stay fully awake for 3 min (Alexa discovery) |
| POST | `/rest/github` | `action=check\|install` | update from GitHub releases |
| POST | `/update` | multipart `firmware` | upload a firmware `.bin` |
| POST | `/rest/reboot`, `/rest/wifi-reset` | | |

```bash
curl -X POST -d state=on -d minutes=60 http://christmas-lights.local/rest/relay
```

---

## Project layout

```
platformio.ini            build config (board, libraries, OTA env)
include/settings.h        all user settings and their defaults
include/web_page.h        the phone web UI (Control / Settings / Device)
include/icons.h           home-screen icons (generated by tools/make_icons.js from tools/icon.svg)
src/main.cpp              relay, power management, schedule, Alexa, OTA, web server
src/settings.cpp          load/save settings (LittleFS JSON)
web/                      GitHub Pages web flasher (ESP Web Tools)
.github/workflows/        CI build, releases, Pages deploy
```

Libraries: ESPAsyncWebServer and ESPAsyncTCP (ESP32Async), fauxmoESP, WiFiManager, ArduinoJson.

## Licence

MIT
