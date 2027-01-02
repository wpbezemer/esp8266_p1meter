# esp8266_p1meter

🇳🇱 [Nederlandse versie](README.nl.md)

[![Release](https://img.shields.io/github/v/release/wpbezemer/esp8266_p1meter)](https://github.com/wpbezemer/esp8266_p1meter/releases/latest)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-green)](LICENSE)
[![Platform: ESP8266 | ESP32-C3](https://img.shields.io/badge/platform-ESP8266%20%7C%20ESP32--C3-orange)](https://www.espressif.com/)

Open-source firmware that reads a **DSMR P1 smart meter** (Netherlands, Belgium) with an ESP8266 or ESP32-C3 and sends the data to **MQTT**, **Home Assistant** and other platforms. Fully local: no cloud, no account, no app required. Includes a web interface, browser-based installation, firmware updates over the network, crash monitoring with a safe mode, and a REST API.

**[→ Install from your browser](https://wpbezemer.github.io/esp8266_p1meter/)** (Chrome or Edge, no Arduino IDE needed) · **[→ Live demo](https://wpbezemer.github.io/esp8266_p1meter/demo/)** (the real web interface with simulated data) · **[→ Home Assistant guide](docs/home-assistant.md)**

<p align="center">
  <img src="docs/images/dashboard.png" alt="Dashboard: live power per phase" width="49%">
  <img src="docs/images/history.png" alt="History: today, yesterday, this month and 30 days" width="49%">
</p>

---

## Contents

- [Features](#features)
- [Works with](#works-with)
- [Which meters?](#which-meters)
- [Hardware](#hardware)
- [Installation](#installation)
- [First setup](#first-setup)
- [Web interface](#web-interface)
- [MQTT topics](#mqtt-topics)
- [Home Assistant](#home-assistant) · [full guide](docs/home-assistant.md)
- [DSMR network port](#dsmr-network-port)
- [JSON topic](#json-topic)
- [HomeWizard-compatible API](#homewizard-compatible-api)
- [Overload and capacity warnings](#overload-and-capacity-warnings)
- [Belgian meters](#belgian-meters)
- [Security](#security)
- [Power failure log](#power-failure-log)
- [Backup, restore and factory reset](#backup-restore-and-factory-reset)
- [Crash monitoring and safe mode](#crash-monitoring-and-safe-mode)
- [Multiple P1 meters on one network](#multiple-p1-meters-on-one-network)
- [Firmware updates](#firmware-updates)
- [REST API](#rest-api)
- [ESP32-C3 (LOLIN C3 mini)](#esp32-c3-lolin-c3-mini)
- [Configuration](#configuration)
- [Tests and releases](#tests-and-releases)
- [Related projects](#related-projects)
- [Credits](#credits)

---

## Features

| Feature | Details |
|---|---|
| **Reads DSMR 5** | Hardware UART, stable at 115200 baud, CRC-checked. Long lines (power failure log, text messages) keep the CRC valid |
| **MQTT** | One topic per value, with delta detection (only changed values) and a full refresh every 5 minutes. Interval 1–3600 s |
| **Home Assistant** | MQTT auto discovery, online/offline status (last will), diagnostic sensors and a firmware update entity |
| **JSON topic** | Optional: all values in one MQTT message in real units (`<root>/json`) |
| **HomeWizard-compatible API** | Optional: local `/api/v1/data` in the HomeWizard P1 (v1) format, for evcc, EV chargers, inverters and the HomeWizard integration |
| **DSMR network port** | Raw telegrams on TCP port 8088 for the Home Assistant *DSMR Smart Meter* integration, Domoticz, DSMR-reader and others, without MQTT |
| **Belgian meters** | Capacity tariff (quarter-hour average and monthly peak), Fluvius gas and IDs |
| **Web interface** | Live dashboard, device info, settings, file manager and firmware update. Dutch and English |
| **Browser installation** | Install with ESP Web Tools and set up WiFi on the same page (Improv) |
| **Updates** | Over the network via `/update`, with a notification on every page and in Home Assistant when a new version is out |
| **Security** | Password (set in the web interface), CSRF protection, state-changing actions only via POST |
| **Crash monitoring** | Crash details kept across reboots; safe mode after 3 crashes so a bad firmware can always be replaced remotely |
| **Multiple meters** | Unique name per device (MQTT client ID, `.local` address, Home Assistant device) |
| **ESP8266 and ESP32-C3** | One code base, both built and tested on every change |

---

## Works with

Anything that speaks MQTT, reads a P1 network port or calls an HTTP API. What is tested is marked ✅; the rest uses standard mechanisms that these platforms support.

| Platform | How to connect |
|---|---|
| **Home Assistant** ✅ | **MQTT** with auto discovery: all sensors appear by themselves under the device *P1 Meter*. Or without MQTT: the built-in **DSMR Smart Meter** integration via the [DSMR network port](#dsmr-network-port) (`socket://<ip>:8088`), or the **HomeWizard Energy** integration via the [compatible API](#homewizard-compatible-api) |
| **Domoticz** | **MQTT**: enable *MQTT Auto Discovery Client Gateway* (Domoticz understands Home Assistant discovery). Or the hardware type **P1 Smart Meter with LAN interface**: IP of the P1 meter, port 8088 (enable the DSMR port first) |
| **openHAB** | **MQTT binding**: it picks up Home Assistant discovery, or add channels for `<root>/<sensor>/state` yourself |
| **Node-RED** | **MQTT in** node on `<root>/json` ([JSON topic](#json-topic)), or an **HTTP request** node on `http://<ip>/api/v1/data` or `/telegram` |
| **ioBroker** | **MQTT** adapter (client), subscribe to `<root>/#` |
| **Homey** | **MQTT Client** app, subscribe to `<root>/+/state` |
| **DSMR-reader** | Remote datalogger / network source on port 8088 |
| **InfluxDB / Grafana** | Telegraf `mqtt_consumer` on `<root>/json` with `data_format = "json"` (example below), or via Node-RED |
| **evcc** | Meter template **HomeWizard P1** with the IP of the P1 meter (enable the [compatible API](#homewizard-compatible-api)) |
| **Inverters, EV chargers, other tools** | Anything that reads a HomeWizard P1 meter locally (API v1) |
| **Scripts** | `curl http://<ip>/api/live` (compact JSON) or `curl http://<ip>/telegram` (full JSON with units) |

`<root>` is the MQTT root topic, `homeassistant/sensor/p1meter` by default (new devices: `homeassistant/sensor/p1meter-<chip id>`).

---

## Which meters?

| Country | Port | Works? |
|---|---|---|
| **Netherlands** | P1, DSMR 4/5 | ✅ |
| **Belgium** | P1, DSMR 5 (Fluvius) | ✅ including capacity tariff |
| **Sweden** | HAN port, DSMR format | Probably (same text format, 115200 baud), not tested yet |
| **Luxembourg** | P1 (Smarty) | ❌ encrypted |
| **Norway / Denmark / Austria** | HAN / M-Bus | ❌ different binary protocol |

---

## Hardware

- **Wemos D1 mini v3/v4** (ESP8266, **4 MB flash**; not the "Lite" with 1 MB) or **LOLIN C3 mini** (ESP32-C3). A NodeMCU works too.
- 10 kΩ resistor, RJ12 jack/cable (RJ11 if you do not use the meter as power supply).
- A PCB design (v2) for the D1 mini or C3 mini, powered by the meter **or** its own USB-C connector, is in [`hardware/PCB.md`](hardware/PCB.md) (Dutch): ready-to-order Gerbers, a KiCad board you can import into EasyEDA Pro, schematic and parts list.

### Wiring (USB powered)

| P1 port pin | ESP pin | Description |
|---|---|---|
| 2 - RTS | 3.3V or 5V | Data request: keep high to receive data |
| 3 - GND | GND | Ground |
| 5 - DATA | RX (GPIO3 on ESP8266, GPIO20 on C3 mini) | Data line (open collector) |

Put a **10 kΩ pull-up** between 3.3V and the DATA pin. The firmware inverts the signal itself, no transistor needed.

### Powered by the meter (RJ12)

| P1 port pin | ESP pin | Description |
|---|---|---|
| 1 - +5V | 5V (via a Schottky diode) | Meter power supply, max. 250 mA (DSMR 5) |
| 2 - RTS | 5V | Data request |
| 3 - GND | GND | Ground |
| 5 - DATA | RX | Data line |
| 6 - GND | GND | Ground |

Add a **470 µF** capacitor near the ESP: WiFi transmit peaks (300–400 mA) exceed what the meter can deliver. See [`hardware/PCB.md`](hardware/PCB.md).

### Active P1 splitter

You can also connect the P1 meter to an output of an **active (powered) P1 splitter** instead of the meter itself. The splitter supplies 5 V on pin 1 (often more than the meter's 250 mA) and forwards the telegram; the firmware sees no difference.

**Check one thing first:** a P1 output must be **open collector** (DSMR standard), and good splitters are. Some cheap splitters drive the data line to **5 V** themselves, which is too much for the RX pin (certainly on the ESP32-C3). Measure with the splitter connected but **without the module**: between **G** and **RX** you should see close to 0 V (the pull-up only gets 3.3 V from the module). Around 5 V? The splitter drives the line itself: don't use it. Look for "open collector" or "DSMR compliant" in the description.

> **After flashing over USB, remove power once completely** (USB and P1 cable) before connecting to the meter. After a USB flash the ESP8266 remembers the "flash mode"; the first software restart (after an update or `/restart`) then hangs until a real power cycle. After one power cycle, all remote updates and restarts are safe.

---

## Installation

### From your browser (recommended)

1. Open **https://wpbezemer.github.io/esp8266_p1meter/** in Chrome or Edge on a computer.
2. Connect the D1 mini or C3 mini with USB (**not** the P1 cable yet) and click **Install**. For a new installation choose **erase**.
3. Right after installing, the page asks to **connect to WiFi** (Improv): pick your network and enter the password.
4. Click the link to the P1 meter and fill in MQTT on the settings page (or enable the DSMR network port).
5. Unplug USB once, then connect the P1 meter to the meter.

If WiFi setup on the page does not work, the P1 meter starts its own setup network `ESP…` after 20 seconds (see [First setup](#first-setup)).

### Arduino IDE

1. Install the board package: **ESP8266** (`esp8266` by ESP8266 Community) or, for the C3, **esp32** (Espressif).
2. Install the libraries below (exact versions are what each release is built and tested with).
3. Open `esp8266_p1meter/esp8266_p1meter.ino`.
4. Board **LOLIN(WEMOS) D1 R2 & mini** (or NodeMCU 1.0) with **Flash Size: 4MB (FS:2MB OTA:~1019KB)**. For the C3: see [ESP32-C3](#esp32-c3-lolin-c3-mini).
5. Optionally copy `secrets.h.example` to `secrets.h` and fill in a fallback WiFi (see [Configuration](#configuration)).
6. Upload.

| Library / core | Version | Where |
|---|---|---|
| ESP8266 core | 3.1.2 | Board Manager |
| ESP32 core (ESP32-C3 only) | 4.0.0 | Board Manager (Espressif) |
| ESP Async WebServer (ESP32Async) | 3.12.1 | Library Manager |
| ESP Async TCP (ESP32Async, ESP8266) | 2.0.0 | Library Manager (not the older "ESPAsyncTCP" fork) |
| Async TCP (ESP32Async, ESP32-C3) | 3.6.1 | Library Manager |
| WiFiManager (tzapu) | 2.0.17 | Library Manager |
| PubSubClient | 2.8 | Library Manager |
| ArduinoJson | 7.2.1 | Library Manager |

> **Keep the Flash Size the same for every build.** WiFi credentials and settings live at the end of the flash, at a location that depends on the Flash Size. A build with a different Flash Size "loses" them and the ESP starts its setup network. `/info` shows a warning if the build does not match the chip.

---

## First setup

With the browser installation you set WiFi on the installation page and MQTT in the web interface. Without it (or as a fallback), the ESP starts a WiFi access point:

1. Connect to the network **`ESP…`** (or **`P1meter-…`** if you set `WIFI_AP_PASSWORD`).
2. A configuration page opens (otherwise go to `192.168.4.1`).
3. Fill in WiFi and, optionally, MQTT host, port, user, password, root topic and Home Assistant discovery (`true`/`false`).
4. Save. The ESP restarts and joins your network.

Then open `http://<name>.local/` (e.g. `http://p1meter-9f4ac7.local/`) or the IP address from your router.

---

## Web interface

| Page | Content |
|---|---|
| `/` Dashboard | Live usage and return, net power chart, per phase (W, A, V), meter readings, gas, grid quality, capacity tariff (Belgium), **today, yesterday and this month** (kWh, gas) and a chart of the **last 24 hours, 30 days or 12 months**, with CSV export. Refreshes every second |
| `/info` | Stability (crashes, safe mode), firmware, memory, WiFi, MQTT, P1 statistics (telegrams, CRC errors, interval), raw telegram for debugging |
| `/settings` | Interval, Home Assistant discovery, DSMR port, MQTT, device name, password |
| `/files` | LittleFS file manager |
| `/update` | Current and latest version, firmware upload with progress bar |

The language follows your browser (Dutch or English); switch with the **NL / EN** button. The page is stored in flash and fetches its data from `/api/*`; the web server is asynchronous, so P1 reading and MQTT keep running while a page is open.


<p align="center"><img src="docs/images/info.png" alt="Info page" width="60%"> <img src="docs/images/phone.png" alt="Dashboard on a phone" width="25%"></p>

### Today, yesterday, this month and the history charts

The day and hour boundaries come from the **meter's own clock**, so no internet or time server is needed. The P1 meter stores the readings at the start of the day and of every hour (about 450 bytes of RAM) and writes them to `/history.bin` once an hour, right after a telegram, so no telegram is missed. After a restart, today's figures continue from that file. Hours when the P1 meter was off are left empty; if the meter is replaced (counters go down), counting starts again.

For the 30-day and 12-month charts the P1 meter also stores the readings at the start of each day (last 32) and each month (last 13) in `/hist-days.bin` and `/hist-months.bin`: no RAM, written once a day. **Download CSV** on the dashboard (or `/api/history.csv`) gives usage, return, net and gas per day and per month; `complete` is 0 for the running period or one that was not fully measured.

---

## MQTT topics

Every value has its own topic: `<root>/<sensor>/state`. Values are integers; Home Assistant divides by 1000 via the discovery `value_template`.

| Topic | Description | Unit |
|---|---|---|
| `consumption_low_tarif`, `consumption_high_tarif` | Energy used, tariff 1 / 2 | Wh (÷1000 = kWh) |
| `returndelivery_low_tarif`, `returndelivery_high_tarif` | Energy returned, tariff 1 / 2 | Wh |
| `actual_consumption`, `actual_returndelivery` | Current total power | W (÷1000 = kW) |
| `l1/l2/l3_instant_power_usage`, `..._return` | Power per phase | W |
| `l1/l2/l3_instant_power_current` | Current per phase | mA (÷1000 = A) |
| `l1/l2/l3_voltage` | Voltage per phase | mV (÷1000 = V) |
| `gas_meter_m3` | Gas | dm³ (÷1000 = m³) |
| `gas_meter_type`, `gas_equipment_id` | Gas meter info | — |
| `actual_tarif_group` | Current tariff (NL: 1 = low, 2 = normal; BE: 1 = day, 2 = night) | — |
| `short_power_outages`, `long_power_outages` | Outage counters | — |
| `short_power_drops`, `short_power_peaks` | Voltage sags / swells | — |
| `dsrm_version`, `dsrm_datetime`, `dsrm_equipment_id` | Meter info and time | — |
| `ip_address` | IP address of the ESP | — |
| `average_demand_quarter`, `max_demand_month` | Belgium only: capacity tariff | W |

Diagnostics and status:

| Topic | Description |
|---|---|
| `<root>/status` | `online` / `offline` (retained, also the MQTT last will; `offline` in safe mode) |
| `<root>/reset_reason/state` | Reason of the last start, e.g. `Exception 28`, `Hardware watchdog`, `Power On` |
| `<root>/crash_count/state` | Consecutive crashes |
| `<root>/safe_mode/state` | `ON` / `OFF` |
| `<root>/crash/state` | JSON with crash details |
| `<root>/event` | Once per start, not retained: `{"event":"boot"|"crash"|"safe_mode", ...}` |
| `<root>/json` | All values in one message (when the JSON topic is enabled) |
| `<root>/last_power_failure/state`, `<root>/power_failures` | End of the last long power failure (ISO time); the full list as JSON (see [power failure log](#power-failure-log)) |
| `<root>/overload/state`, `<root>/capacity_warning/state` | `ON` / `OFF`, when the limit is set (see [warnings](#overload-and-capacity-warnings)) |
| `<root>/wifi_rssi/state`, `<root>/uptime/state`, `<root>/free_heap/state` | WiFi signal (dBm), uptime (s), free memory (bytes); every minute, diagnostic sensors in Home Assistant |
| `<root>/firmware/state`, `<root>/firmware/latest` | Installed version; latest version (set by Home Assistant, see below) |

---

## Home Assistant

> 📘 **[Home Assistant guide](docs/home-assistant.md)**: Energy dashboard, dynamic prices, evcc and automations, step by step.

### MQTT auto discovery

With discovery enabled (during setup or on `/settings`), all sensors appear under the device **P1 Meter** (new devices: *P1 Meter &lt;chip id&gt;*), ready for the Energy dashboard. When the ESP goes offline, the sensors become *unavailable* instead of showing the last value.

### Firmware update notification

The ESP8266 has too little memory for HTTPS to GitHub, so Home Assistant checks for new releases and passes the version on via MQTT. The P1 meter then shows up under **Settings → Updates** when a new version is out. Add to `configuration.yaml` (adjust the topic if you use a different root topic):

```yaml
rest:
  - resource: https://api.github.com/repos/wpbezemer/esp8266_p1meter/releases/latest
    scan_interval: 21600   # every 6 hours
    sensor:
      - name: P1 meter latest firmware
        unique_id: p1meter_latest_firmware
        value_template: "{{ value_json.tag_name | replace('v', '') }}"

automation:
  - alias: "P1 meter: latest firmware version to MQTT"
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_latest_firmware
      - platform: homeassistant
        event: start
    condition:
      - condition: template
        value_template: "{{ states('sensor.p1_meter_latest_firmware') not in ['unknown', 'unavailable', ''] }}"
    action:
      - service: mqtt.publish
        data:
          topic: homeassistant/sensor/p1meter/firmware/latest
          payload: "{{ states('sensor.p1_meter_latest_firmware') }}"
          retain: true
```

### Restart from Home Assistant

```yaml
rest_command:
  p1meter_restart:
    url: "http://192.168.1.50/restart"
    method: post
    headers:
      X-P1-Request: "1"
    # only if you set a password:
    username: admin
    password: !secret p1meter_password
```

### Automation examples

Restart out of safe mode, at most once an hour (otherwise a bad firmware could loop: restart → 3 crashes → safe mode → restart …):

```yaml
automation:
  - alias: "P1 meter: restart out of safe mode"
    mode: single
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_safe_mode
        to: "ON"
        for: "00:02:00"
    condition:
      - condition: template
        value_template: >
          {{ this.attributes.last_triggered is none or
             (now() - this.attributes.last_triggered).total_seconds() > 3600 }}
    action:
      - service: notify.notify
        data:
          message: "P1 meter in safe mode after a crash: {{ states('sensor.p1_meter_reset_reason') }}. Restarting..."
      - service: rest_command.p1meter_restart
```

Notify on every crash (MQTT event):

```yaml
automation:
  - alias: "P1 meter: crash"
    trigger:
      - platform: mqtt
        topic: "homeassistant/sensor/p1meter/event"
    condition:
      - condition: template
        value_template: "{{ trigger.payload_json.event in ['crash', 'safe_mode'] }}"
    action:
      - service: notify.notify
        data:
          message: "P1 meter {{ trigger.payload_json.event }}: {{ trigger.payload_json.reason }} ({{ trigger.payload_json.crash_count }}x)"
```

> Entity names depend on your installation; check them under *Settings → Devices → P1 Meter*.

---

## DSMR network port

The P1 meter can pass the raw telegrams through on a network port, like a "ser2net" P1 reader. This works with the built-in Home Assistant **DSMR Smart Meter** integration (no MQTT broker needed), Domoticz (*P1 Smart Meter with LAN interface*), DSMR-reader and similar tools.

1. Enable **DSMR network port** on `/settings` (port `8088`, configurable with `DSMR_TCP_PORT` in `variables.h`).
2. Home Assistant: **Settings → Devices & services → Add integration → DSMR Smart Meter**, enter `socket://<ip>:8088`, DSMR version **5** (Netherlands) or **5B** (Belgium).

MQTT and the DSMR port can run at the same time. Max. 2 simultaneous connections; a connection that cannot keep up is dropped so P1 reading never blocks.

---

## JSON topic

Enable **JSON topic** on `/settings`. After every update with changes, the P1 meter then also publishes one message on `<root>/json` (not retained) with all values in real units:

```json
{"ts":"270102142617W","tariff":2,"power_w":2704,"power_import_w":2704,"power_export_w":0,
 "energy_import_kwh":21086.766,"energy_import_t1_kwh":11916.392,"energy_import_t2_kwh":9170.374,
 "energy_export_kwh":15773.017,"energy_export_t1_kwh":4765.378,"energy_export_t2_kwh":11007.639,
 "l1_power_import_w":94,"l1_power_export_w":0,"l1_current_a":1.000,"l1_voltage_v":224.000,
 "l2_...":"...","l3_...":"...","gas_m3":3699.537,
 "short_outages":18,"long_outages":11,"voltage_sags_l1":0,"voltage_swells_l1":5}
```

`power_w` is net power (negative when returning). L2/L3 are left out on single-phase meters, gas when there is no gas meter, and Belgian meters add `average_demand_quarter_w` and `max_demand_month_w`. The separate topics keep working.

Telegraf example (InfluxDB):

```toml
[[inputs.mqtt_consumer]]
  servers = ["tcp://192.168.1.10:1883"]
  topics = ["homeassistant/sensor/p1meter/json"]
  data_format = "json"
  json_string_fields = ["ts"]
  name_override = "p1meter"
```

## HomeWizard-compatible API

Many tools can already read a HomeWizard P1 meter over the local network (API v1). Enable **HomeWizard-compatible API** on `/settings` and the P1 meter answers in the same format:

| Endpoint | Content |
|---|---|
| `GET /api` | Device info: `{"product_type":"HWE-P1","product_name":"P1 meter (tedzor)","serial":"<mac>","firmware_version":"…","api_version":"v1"}` |
| `GET /api/v1/data` | Current values: `active_power_w`, `total_power_import_kwh`, per phase power, voltage and current, gas, outages, WiFi, and for Belgian meters `active_power_average_w` / `montly_power_peak_w` |

- **evcc:** meter template *HomeWizard P1*, host = IP of the P1 meter.
- **Home Assistant:** the *HomeWizard Energy* integration finds the P1 meter via mDNS (after a restart) or add it with its IP address.
- The API is read-only and needs no login, like the real device. It is off by default.

> This is an independent, compatible implementation of the publicly documented HomeWizard local API (v1) for interoperability. It is not affiliated with or endorsed by HomeWizard. API v2 (with token) is not supported.

---

## Overload and capacity warnings

Set limits on `/settings` → **Warnings** (both off by default):

| Warning | Limit | On | Off |
|---|---|---|---|
| **Overload per phase** | Max. current in A, e.g. 25 for a 3×25 A connection | a phase stays at or above the limit for 10 s | 30 s at least 1 A below the limit |
| **Capacity tariff** (Belgium) | Max. quarter-hour average in kW | the quarter-hour average stays at or above the limit for 10 s | 30 s below 95 % of the limit |

The current per phase is the highest of what the meter reports (often whole amperes) and power ÷ voltage (usage + return), which also gives decimals. A short peak, like a motor starting, does not trigger the warning.

- **Dashboard:** a red message at the top, and a load bar per phase (green, orange from 80 %, red at the limit).
- **Home Assistant:** binary sensors **Overload** and **Capacity Warning** (device class *problem*), created only when the limit is set. MQTT: `<root>/overload/state` and `<root>/capacity_warning/state` (`ON`/`OFF`, retained).
- **`/info`:** status, limit, how often it happened since the start, and the last time (meter time).

> ⚠️ The **capacity tariff warning has not been tested on a real Belgian meter** yet (it was built and tested with sample telegrams). Feedback is welcome in an issue, with a raw telegram from `/info`.

Example: pause an EV charger while a phase is overloaded.

```yaml
automation:
  - alias: "P1 meter: pause charger on overload"
    trigger:
      - platform: state
        entity_id: binary_sensor.p1_meter_overload
        to: "on"
    action:
      - service: switch.turn_off
        target:
          entity_id: switch.ev_charger
```

## Belgian meters

Belgian (Fluvius) meters are supported, including the **capacity tariff**: `average_demand_quarter` (current quarter-hour average) and `max_demand_month` (highest quarter this month), as MQTT/Home Assistant sensors and on the dashboard. Gas (`0-n:24.2.3`), version (`0-0:96.1.4`) and gas meter ID (`0-n:96.1.1`) are read too. The capacity fields only appear when the meter sends them.

**Gas meter on any M-Bus channel.** The gas meter is found automatically on channel 1 to 4 (`0-n:24.1.0` type 003), for example channel 2 after the gas meter was replaced. A water meter (type 007) is ignored. `/info` shows the channel when it is not 1.

---

## Security

- **Password:** set it on `/settings` → *Security* (8–32 characters, user `admin`). It protects the pages and all actions, and after a restart also Arduino OTA. Without a password every page shows a warning. Forgotten? Reinstall over USB with *erase*.
- **CSRF protection:** actions that change something only work with **POST** and the header `X-P1-Request: 1`. Another website cannot add that header, so a malicious page cannot control the P1 meter through your browser. The web interface does this automatically.
- Read-only calls (`/telegram`, `/api/live`, `/version`, `/interval`, `/update/check`) work with a plain GET, without login.

---

## Power failure log

The meter keeps a list of the last (up to 10) **long power failures** itself: when each one ended and how long it lasted. The P1 meter reads that list:

- **`/info`:** the section *Power failures (long)*, newest first.
- **Home Assistant:** sensor **Last Power Failure** (a timestamp, for example "3 days ago"), with the whole list as attributes (`count`, `last_duration_s`, `failures`). Created as soon as the meter sends the list.
- **MQTT:** `<root>/last_power_failure/state` (ISO time, e.g. `2027-01-02T18:19:41+01:00`) and `<root>/power_failures` (JSON), both retained and only sent when the list changes.

Short outages are only counted by the meter (*Short Power Outages*), not logged. The list stays in the meter, so after a restart of the P1 meter it is complete again right away.

## Backup, restore and factory reset

On `/settings` → **Backup and reset**:

| Button | What it does |
|---|---|
| **Export settings** | Downloads `p1meter-settings-<name>-<date>.json`: MQTT broker (without password), interval, options and warning limits |
| **Import** | Applies such a file. Passwords and WiFi are not in the file and stay unchanged. Tick *Also take over the device name* only when the new board replaces the old one |
| **Erase settings** | Everything back to default (MQTT, warnings, password, options). **WiFi and history are kept**, so the P1 meter stays reachable at the same address; safe to do remotely |
| **Erase everything** | Also WiFi, history and files. The P1 meter then starts its own WiFi network for setup, so **you need to be nearby** |

The device name and the Home Assistant device ID are always kept, so Home Assistant recognises the P1 meter again after you set it up.

Moving to a new board (for example from ESP8266 to ESP32-C3): export on the old one, install the new one, connect it to WiFi, import with *Also take over the device name* ticked, and enter the MQTT password.

> A new board has its own chip ID, so Home Assistant sees it as a **new device**. Select the new sensors in the Energy dashboard and remove the old device afterwards (the old statistics stay).

## Crash monitoring and safe mode

- **Crash details:** on a crash (exception, watchdog, panic, brownout on the C3), the reason, addresses, uptime, free memory and meter time are kept in RTC memory and shown on `/info` and in Home Assistant after the restart. Decode the addresses with the **ESP Exception Decoder** and the `.elf` file from the release.
- **Safe mode:** after 3 crashes shortly after each other, the ESP starts with WiFi, the web pages, `/update` and OTA only (no P1 reading, no MQTT data). A bad firmware can always be replaced remotely. A normal restart (`/restart`) returns to normal mode; `/restart?safe=1` starts in safe mode on purpose.
- **WiFi:** reconnects every minute, restarts after 30 minutes without WiFi.

---

## Multiple P1 meters on one network

Each P1 meter has its own **device name**, used for `http://<name>.local/`, the MQTT client ID, Arduino OTA and the router hostname.

- **New installations:** unique automatically, e.g. `p1meter-9f4ac7`, with their own root topic and Home Assistant device.
- **Installations from before 2.13.0:** keep `p1meter` and their Home Assistant device, so sensors and history stay.
- **Change it:** `/settings` → *Device*.

---

## Firmware updates

- **Web:** `/update` shows the current and latest version (checked by your browser at GitHub; the ESP never connects to the internet) with a download button for the right file (`firmware.bin` for ESP8266, `firmware-esp32c3.bin` for the C3). Upload it on the same page.
- **Notification:** a banner on every page and, with the YAML above, in Home Assistant.
- **Arduino OTA:** port `8266`, hostname = device name, password = the web password (or `OTA_PASSWORD` if none is set).

---

## REST API

Base URL `http://<ip>/`. Actions (POST) need the header `X-P1-Request: 1`, and login if a password is set. An old GET on an action returns `405` with an explanation.

| Method | Endpoint | Description |
|---|---|---|
| `GET` | `/` | Dashboard for browsers; `Ok - P1Meter v…` for scripts |
| `GET` | `/version` | Firmware version |
| `GET` | `/telegram` | Last valid telegram as JSON with units |
| `GET` | `/api/live` | Current values, compact JSON |
| `GET` | `/api/info` | Device info and statistics |
| `GET` / `POST` | `/api/settings` | Read / change settings (only the fields sent) |
| `GET` | `/api`, `/api/v1/data` | HomeWizard-compatible API (when enabled, no login) |
| `GET` | `/api/history/long` | Readings at the start of each of the last 32 days and 13 months |
| `GET` | `/api/history.csv` | Usage per day and per month as CSV |
| `GET` | `/api/history` | Meter readings at the start of today, yesterday's totals and the readings at the start of each of the last 25 hours |
| `GET` | `/api/raw` | Raw telegram for debugging (`202` while capturing, then `200`; `?free=1` frees the memory) |
| `GET` | `/interval` | Current MQTT interval |
| `POST` | `/interval/set?seconds=<1-3600>` | Set the interval (no restart) |
| `POST` | `/restart` | Restart (`?safe=1` = safe mode) |
| `POST` | `/api/reset?mode=settings` | Factory reset: erase settings, keep WiFi and history (restarts) |
| `POST` | `/api/reset?mode=all` | Erase everything including WiFi; the P1 meter starts its setup network |
| `POST` | `/haon`, `/haoff` | Home Assistant discovery on / off |
| `POST` | `/mqtt?server=<host>` | Change the MQTT server (restarts) |
| `GET` | `/update/check` | Version, platform, repository |
| `POST` | `/update/upload` | Firmware upload (multipart) |
| `GET` | `/api/fs/list`, `/api/fs/file?path=` | Files on LittleFS |
| `POST` | `/api/fs/upload`, `/api/fs/delete` | Upload / delete a file |

```bash
curl http://192.168.1.50/api/live
curl -X POST -H "X-P1-Request: 1" -u admin:yourpassword http://192.168.1.50/restart
curl -X POST -H "X-P1-Request: 1" "http://192.168.1.50/interval/set?seconds=5"
```

---

## ESP32-C3 (LOLIN C3 mini)

The same firmware runs on an ESP32-C3: much more memory (~280 KB free instead of ~25 KB) and the P1 data on its own UART, so USB stays free for flashing and debugging even with the P1 cable connected. *Not yet tested on hardware.*

- **Browser installation** detects the C3 automatically; **updates** via `/update` pick `firmware-esp32c3.bin`.
- **Arduino IDE:** board *ESP32C3 Dev Module*, *USB CDC On Boot: Enabled*, *Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)*. Use **Async TCP** instead of ESP Async TCP.
- **P1 data pin:** `P1_RX_PIN` in `variables.h`, GPIO20 by default (the RX position, same as RX on the D1 mini).
- **First flash does not work?** Hold the BOOT button while plugging in USB and try again.

---

## Configuration

Most settings can be changed in the web interface. Compile-time defaults are in `esp8266_p1meter/variables.h`:

| Setting | Default | Description |
|---|---|---|
| `UPDATE_INTERVAL` | 60000 ms | Initial MQTT interval (later via `/settings`) |
| `WIFI_RECONNECT_INTERVAL` / `WIFI_RESTART_AFTER` | 1 min / 30 min | WiFi recovery |
| `MQTT_RECONNECT_INTERVAL` | 5000 ms | MQTT reconnect interval |
| `HOSTNAME` | `p1meter` | Name for installations from before 2.13.0 |
| `MQTT_ROOT_TOPIC` | `homeassistant/sensor/p1meter` | Default root topic |
| `HA_DISCOVERY_PREFIX` | `homeassistant` | Discovery prefix (firmware update entity) |
| `DSMR_TCP_PORT` | 8088 | DSMR network port |
| `P1_RX_PIN` | 20 | ESP32-C3 P1 data pin |
| `WIFI_AP_PASSWORD` | empty | Password for the setup access point (min. 8 characters) |
| `OTA_PASSWORD` | `admin` | Arduino OTA password while no web password is set |
| `WEB_USER` / `WEB_PASS` | empty | Defaults if no password is set in the web interface |
| `GITHUB_USER` / `GITHUB_REPO` | `wpbezemer` / `esp8266_p1meter` | Repository for the version check |

**Fallback WiFi:** copy `secrets.h.example` to `secrets.h` and fill in your WiFi. If the ESP has no saved WiFi, it connects with these instead of waiting in the setup network. `secrets.h` is not in git; never publish a `.bin` built with it.

**Debug output:** set `#define DEBUG 1` in the `.ino` (Serial, 115200 baud). On the ESP8266 this shares the P1 UART; on the C3 it goes over USB.

---

## Tests and releases

`tests/` contains host tests (g++ and Python 3) that use the real firmware functions: Dutch and Belgian telegrams, CRC handling and long lines, the DSMR port and raw telegram (byte for byte), crash monitoring, device identity and the Improv protocol.

```bash
python3 tests/run_tests.py
```

The GitHub Action runs the tests on every push, then builds ESP8266 (two library versions) and ESP32-C3 with pinned versions. A release:

1. Bump `APPVERSION` in `esp8266_p1meter/settings.h` and add a `## X.Y.Z` section to [`RELEASE_NOTES.md`](RELEASE_NOTES.md).
2. Merge to `master` (the installation page updates automatically).
3. On GitHub: **Releases → Draft a new release**, tag `vX.Y.Z` (*create new tag on publish*, target `master`) → **Publish**. The Action checks the tag against `APPVERSION` and attaches the firmware files.

---

## Related projects

| Project | Description |
|---|---|
| [ha-energie-overzicht-card](https://github.com/wpbezemer/ha-energie-overzicht-card) | Home Assistant card: grid usage, solar production and return, self-sufficiency |
| [ha-energie-card-3fase](https://github.com/wpbezemer/ha-energie-card-3fase) | Home Assistant card: per-phase detail for 3-phase meters with history chart |

Both work directly with the MQTT topics of this firmware and can be installed with HACS.

---

## Credits

| Project | Author | Contribution |
|---|---|---|
| [esp8266_p1meter](https://github.com/fliphess/esp8266_p1meter) | fliphess | Original project |
| [esp8266_p1meter](https://github.com/daniel-jong/esp8266_p1meter) | daniel-jong | DSMR 5 support, hardware UART |
| [P1-Meter-ESP8266](https://github.com/jantenhove/P1-Meter-ESP8266) | jantenhove | Early ESP8266 P1 implementation |
| [P1-Meter-ESP8266-MQTT](https://github.com/neographikal/P1-Meter-ESP8266-MQTT) | neographikal | MQTT integration |
| [Slimme meter uitlezen](http://gejanssen.com/howto/Slimme-meter-uitlezen/) | gejanssen.com | DSMR P1 protocol documentation |

License: [GPL-3.0](LICENSE)
