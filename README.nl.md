# esp8266_p1meter

🇬🇧 [English version](README.md)

[![Release](https://img.shields.io/github/v/release/wpbezemer/esp8266_p1meter)](https://github.com/wpbezemer/esp8266_p1meter/releases/latest)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-green)](LICENSE)
[![Platform: ESP8266 | ESP32-C3](https://img.shields.io/badge/platform-ESP8266%20%7C%20ESP32--C3-orange)](https://www.espressif.com/)

Software voor de ESP8266 die DSMR5 P1 slimme meter data uitleest en verstuurt naar een MQTT broker — met OTA firmware updates via web en Arduino, WiFi- en MQTT-configuratie via WiFiManager, Home Assistant Auto Discovery, een webinterface en een volledige REST API.

**[→ Installeren vanuit je browser](https://wpbezemer.github.io/esp8266_p1meter/)** · **[→ Live demo](https://wpbezemer.github.io/esp8266_p1meter/demo/)** (de echte webinterface met nepgegevens) · **[→ Home Assistant handleiding](docs/home-assistant.nl.md)**

<p align="center">
  <img src="docs/images/dashboard.png" alt="Dashboard: live vermogen per fase" width="49%">
  <img src="docs/images/history.png" alt="Geschiedenis: vandaag, gisteren, deze maand en 30 dagen" width="49%">
</p>

---

## Inhoudsopgave

- [Over dit project](#over-dit-project)
- [Functies](#functies)
- [Benodigdheden](#benodigdheden)
- [Hardware aansluiting](#hardware-aansluiting)
- [Installatie](#installatie)
- [Eerste configuratie](#eerste-configuratie)
- [MQTT topics](#mqtt-topics)
- [Webinterface](#webinterface)
- [Storingslogboek](#storingslogboek)
- [Back-up, terugzetten en fabrieksreset](#back-up-terugzetten-en-fabrieksreset)
- [Crash bewaking en veilige modus](#crash-bewaking-en-veilige-modus)
- [REST API](#rest-api)
- [Home Assistant Auto Discovery](#home-assistant-auto-discovery) · [volledige handleiding](docs/home-assistant.nl.md)
- [JSON Telegram endpoint](#json-telegram-endpoint)
- [OTA updates](#ota-updates)
- [Firmware update via web](#firmware-update-via-web)
- [Debug modus](#debug-modus)
- [Instellingen aanpassen](#instellingen-aanpassen)
- [Gerelateerde projecten](#gerelateerde-projecten)
- [Release notes](#release-notes)
- [Credits](#credits)

---

## Over dit project

De originele firmware had moeite met DSMR5.0 meters die elke seconde een telegram sturen op 115200 baud. SoftwareSerial kon dit niet bijhouden en ontving regelmatig corrupte berichten. Deze versie gebruikt de hardware UART (RX) poort, wat stabiel werkt op hoge baudrates.

Verder uitgebreid met een volledige REST API, Home Assistant Auto Discovery, delta detection voor efficiënte MQTT updates, een configureerbaar update interval dat tot 1 seconde kan, een webinterface en een web-gebaseerde firmware updater.

---

## Functies

| Functie | Details |
|---------|---------|
| **DSMR5 uitlezen** | Hardware UART, stabiel op 115200 baud |
| **MQTT publicatie** | 30 topics, elk afzonderlijk |
| **Delta detection** | Stuurt alleen gewijzigde waarden — maakt 1 sec interval realistisch |
| **Configureerbaar interval** | 1–3600 seconden, via API instelbaar zonder herstart, opgeslagen in EEPROM |
| **HA Auto Discovery** | Alle sensors verschijnen automatisch in Home Assistant |
| **Per-fase teruglevering** | L1, L2, L3 teruglevering als aparte MQTT topics |
| **REST API** | 12 endpoints voor beheer, monitoring en configuratie |
| **JSON telegram endpoint** | Laatste telegram beschikbaar als JSON via HTTP |
| **Crash bewaking** | Crash-info bewaard en zichtbaar op `/info` en in HA; veilige modus na 3 crashes; online/offline status via MQTT last will |
| **Webinterface** | Dashboard, device info, instellingen, bestandsbeheer en firmware update in de browser |
| **Web OTA updater** | Firmware updaten via browser — GitHub download of eigen .bin upload |
| **Versiecheck** | De update-pagina toont of er een nieuwere GitHub release is (check door je browser, niet door de ESP) |
| **Arduino OTA** | Draadloos firmware updaten via Arduino IDE |
| **WiFiManager** | WiFi + MQTT configuratie via captive portal — geen hercompilatie nodig |
| **Stabiele reconnect** | WiFi reconnect elke 15 min, MQTT elke 5 sec, HA discovery herverstuurd na reconnect |
| **Versienummer** | Zichtbaar via Serial, REST API, web updater en Home Assistant device info |
| **DEBUG flag** | Alle Serial output achter compile-time flag — standaard uit in productie |

---

## Benodigdheden

**Hardware:**
- ESP8266 (getest: NodeMCU v1/v3, Wemos D1 Mini)
- 10kΩ weerstand
- RJ11 (4-pins) of RJ12 (6-pins) kabel — RJ12 kan de ESP ook voeden vanuit de meter
- Of het PCB-ontwerp (v2) voor een D1 mini of C3 mini, gevoed uit de meter **of** een eigen USB-C aansluiting: [`hardware/PCB.md`](hardware/PCB.md): Gerbers om direct te bestellen, een KiCad-bord dat je in EasyEDA Pro kunt importeren, schema en onderdelenlijst

**Software / libraries (Arduino IDE):**

Met precies deze versies wordt elke release gebouwd en getest. Nieuwere versies werken meestal ook, maar zijn niet getest.

| Library / core | Versie | Installatie |
|---|---|---|
| ESP8266 core | 3.1.2 | Board Manager (`esp8266`) |
| ESP32 core (alleen ESP32-C3) | 4.0.0 | Board Manager (`esp32` van Espressif) |
| `ESP Async WebServer` (ESP32Async) | 3.12.1 | Library Manager |
| `ESP Async TCP` (ESP32Async, ESP8266) | 2.0.0 | Library Manager (niet de oudere "ESPAsyncTCP" fork) |
| `Async TCP` (ESP32Async, ESP32-C3) | 3.6.1 | Library Manager |
| `WiFiManager` (tzapu) | 2.0.17 | Library Manager |
| `PubSubClient` | 2.8 | Library Manager |
| `ArduinoJson` | 7.2.1 | Library Manager |
| `ArduinoOTA`, `LittleFS`, `EEPROM` | — | ingebouwd in de core |

---

## Hardware aansluiting

### Standaard (via USB voeding)

| P1 poort pin | ESP8266 pin | Omschrijving |
|-------------|-------------|-------------|
| 2 - RTS | 3.3V | Request To Send — hoog houden om data te ontvangen |
| 3 - GND | GND | Ground |
| 5 - RXD | RX (GPIO3) | Data lijn |

Gebruik een **10kΩ pull-up weerstand** tussen 3.3V en de DATA (RXD) pin van de P1 poort. Zonder deze weerstand is het signaal geïnverteerd en ontvangt de ESP geen data.

### Optioneel: gevoed door de meter (RJ12)

| P1 poort pin | ESP8266 pin | Omschrijving |
|-------------|-------------|-------------|
| 1 - 5V out | 5V / VIN | Voeding vanuit de meter |
| 2 - RTS | 3.3V | Request To Send |
| 3 - GND | GND | Ground |
| 5 - RXD | RX (GPIO3) | Data lijn |
| 6 - GND | GND | Ground |

> Werkt op de meeste DSMR5+ meters. Op een Landis+Gyr E360 werkt 3.3V op RTS — 5V voeding is niet noodzakelijk.

### Actieve P1-splitter

Je kunt de P1 meter ook aansluiten op een uitgang van een **actieve (gevoede) P1-splitter** in plaats van op de meter zelf. De splitter levert 5 V op pin 1 (vaak meer dan de 250 mA van de meter) en stuurt het telegram door; de firmware merkt geen verschil.

**Controleer één ding eerst:** een P1-uitgang hoort **open collector** te zijn (DSMR-norm), en goede splitters doen dat. Sommige goedkope splitters sturen de datalijn zelf naar **5 V**; dat is te veel voor de RX-pin (zeker bij de ESP32-C3). Meet met de splitter aangesloten maar **zonder module**: tussen **G** en **RX** hoort bijna 0 V te staan (de pull-up krijgt pas 3,3 V van de module). Rond 5 V? Dan stuurt de splitter de lijn zelf: gebruik hem dan niet. Let op "open collector" of "DSMR-conform" in de beschrijving.

---

## Installatie

### Via de browser (aanbevolen)

Open **https://wpbezemer.github.io/esp8266_p1meter/** in Chrome of Edge op een computer, sluit de D1 mini (of C3 mini) met USB aan en klik op **Installeren**. Geen Arduino IDE of libraries nodig.

Direct na de installatie vraagt de pagina om **verbinding te maken met WiFi** (Improv): kies je netwerk, vul het wachtwoord in, en klik op de link naar de P1 meter om MQTT in te stellen. Haal daarna één keer de stroom eraf voordat je hem aan de meter hangt.

Lukt het WiFi instellen via de pagina niet, dan start de P1 meter na 20 seconden het setup netwerk `ESP…` als reserve.

### Arduino IDE

1. Installeer de **ESP8266 board package** via **Tools → Board → Board Manager** — zoek op `esp8266`
2. Installeer alle benodigde libraries via **Tools → Manage Libraries**
3. Open `esp8266_p1meter/esp8266_p1meter.ino`
4. Pas `OTA_PASSWORD` aan in `variables.h` — gebruik iets unieks, standaard is `admin`
5. Stel `GITHUB_USER` en `GITHUB_REPO` in `variables.h` in op jouw GitHub repo (voor de versie-melding op `/update`)
6. Selecteer het juiste board: **Tools → Board → LOLIN(WEMOS) D1 R2 & mini** (of NodeMCU 1.0) en **Flash Size: 4MB (FS:2MB OTA:~1019KB)**
7. Selecteer de juiste COM poort
8. Klik op **Upload**

### PlatformIO

1. Open het project in PlatformIO
2. Pas `OTA_PASSWORD` aan in `variables.h`
3. Klik op **Upload**

---

> **Flash Size vast houden.** De WiFi gegevens en de EEPROM (MQTT instellingen) staan aan het einde van de flash, op een plek die afhangt van **Tools → Flash Size**. Compileer je een update met een andere Flash Size dan de vorige build, dan "verdwijnen" die instellingen en start de ESP het setup netwerk. Gebruik daarom altijd dezelfde instelling, bijvoorbeeld `4MB (FS:2MB OTA:~1019KB)`. Op `/info` staat een waarschuwing als de build niet bij de chip past.
>
> **Reserve WiFi (optioneel).** Kopieer `secrets.h.example` naar `secrets.h` en vul je WiFi in. Heeft de ESP geen opgeslagen WiFi, dan verbindt hij daarmee in plaats van in het setup netwerk te blijven hangen. `secrets.h` staat niet in git; zet een `.bin` met je eigen WiFi erin nooit in een openbare release.

> **Na flashen via USB: haal de stroom er één keer helemaal af** (USB en P1-kabel los) voordat je de ESP aan de meter hangt. De ESP8266 onthoudt na een USB-flash de "flash-modus"; de eerste software-herstart (bijvoorbeeld na een update via `/update` of `/restart`) blijft dan hangen tot er een echte stroomonderbreking komt. Na één keer stroomloos zijn alle updates en herstarts op afstand veilig.

### ESP32-C3 (LOLIN C3 mini)

Dezelfde firmware draait ook op een ESP32-C3. Voordelen: veel meer geheugen (~280 KB vrij in plaats van ~27 KB) en de P1 data op een eigen pin, zodat de USB poort vrij blijft voor flashen en debug, ook met de P1 kabel aangesloten.

- **Via de browser:** de installatiepagina herkent zelf dat er een ESP32-C3 is aangesloten.
- **Updates:** via `/update`; de pagina kiest automatisch `firmware-esp32c3.bin` uit de release.
- **Arduino IDE:** board *ESP32C3 Dev Module*, *USB CDC On Boot: Enabled*, *Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)*. Libraries: dezelfde als voor de ESP8266, maar **AsyncTCP** (ESP32Async) in plaats van ESPAsyncTCP.
- **P1 data pin:** `P1_RX_PIN` in `variables.h`, standaard GPIO20 (de plek van RX, gelijk aan RX op de D1 mini).
- **Eerste keer flashen lukt niet?** Houd de BOOT knop ingedrukt terwijl je de USB kabel insteekt, en probeer opnieuw.

## Eerste configuratie

Na het flashen start de ESP als WiFi Access Point:

1. Zoek op je telefoon of laptop naar het netwerk **`ESP******`** en verbind ermee
2. Er verschijnt automatisch een configuratiepagina — anders navigeer naar `192.168.4.1`
3. Vul in:
   - **WiFi SSID + wachtwoord**
   - **MQTT hostname** (IP-adres of hostname van je broker, bijv. `192.168.1.10`)
   - **MQTT port** (standaard `1883`)
   - **MQTT gebruikersnaam** (leeg laten indien geen authenticatie)
   - **MQTT wachtwoord** (leeg laten indien geen authenticatie)
   - **MQTT root topic** (standaard `homeassistant/sensor/p1meter`)
   - **Home Assistant discovery** (`true` of `false`)
4. Klik op **Save** — de ESP herstart en verbindt met je netwerk

Het IP-adres is daarna te vinden via je router, de seriële monitor, of het MQTT topic `homeassistant/sensor/p1meter/ip_address/state`.

---

## MQTT topics

Alle waarden worden verstuurd naar hun eigen topic:

```
{MQTT_ROOT_TOPIC}/{sensor_id}/state
```

Met de standaard root topic `homeassistant/sensor/p1meter`:

### Energie

| Topic | Omschrijving | Eenheid |
|-------|-------------|---------|
| `.../consumption_low_tarif/state` | Verbruik laag tarief | Wh (÷1000 = kWh) |
| `.../consumption_high_tarif/state` | Verbruik hoog tarief | Wh (÷1000 = kWh) |
| `.../returndelivery_low_tarif/state` | Teruglevering laag tarief | Wh (÷1000 = kWh) |
| `.../returndelivery_high_tarif/state` | Teruglevering hoog tarief | Wh (÷1000 = kWh) |

### Actueel vermogen

| Topic | Omschrijving | Eenheid |
|-------|-------------|---------|
| `.../actual_consumption/state` | Totaal actueel verbruik | W (÷1000 = kW) |
| `.../actual_returndelivery/state` | Totale actuele teruglevering | W (÷1000 = kW) |
| `.../l1_instant_power_usage/state` | L1 actueel verbruik | W (÷1000 = kW) |
| `.../l2_instant_power_usage/state` | L2 actueel verbruik | W (÷1000 = kW) |
| `.../l3_instant_power_usage/state` | L3 actueel verbruik | W (÷1000 = kW) |
| `.../l1_instant_power_return/state` | L1 actuele teruglevering | W (÷1000 = kW) |
| `.../l2_instant_power_return/state` | L2 actuele teruglevering | W (÷1000 = kW) |
| `.../l3_instant_power_return/state` | L3 actuele teruglevering | W (÷1000 = kW) |

### Stroom & spanning

| Topic | Omschrijving | Eenheid |
|-------|-------------|---------|
| `.../l1_instant_power_current/state` | L1 stroom | mA (÷1000 = A) |
| `.../l2_instant_power_current/state` | L2 stroom | mA (÷1000 = A) |
| `.../l3_instant_power_current/state` | L3 stroom | mA (÷1000 = A) |
| `.../l1_voltage/state` | L1 spanning | mV (÷1000 = V) |
| `.../l2_voltage/state` | L2 spanning | mV (÷1000 = V) |
| `.../l3_voltage/state` | L3 spanning | mV (÷1000 = V) |

### Gas

| Topic | Omschrijving | Eenheid |
|-------|-------------|---------|
| `.../gas_meter_m3/state` | Gasverbruik | dm³ (÷1000 = m³) |
| `.../gas_meter_type/state` | Type gasmeter | — |
| `.../gas_equipment_id/state` | Serienummer gasmeter | — |

### Status & info

| Topic | Omschrijving |
|-------|-------------|
| `.../actual_tarif_group/state` | Huidig tarief (1 = laag, 2 = hoog) |
| `.../short_power_outages/state` | Aantal korte stroomonderbrekingen |
| `.../long_power_outages/state` | Aantal lange stroomonderbrekingen |
| `.../short_power_drops/state` | Aantal korte spanningsdalingen |
| `.../short_power_peaks/state` | Aantal korte spanningspieken |
| `.../dsrm_version/state` | DSMR versie van de meter |
| `.../dsrm_datetime/state` | Datum/tijd van het laatste telegram |
| `.../dsrm_equipment_id/state` | Serienummer elektriciteitsmeter |
| `.../ip_address/state` | Huidig IP-adres van de ESP |
| `.../status` | `online` / `offline` (retained, ook MQTT last will). In veilige modus `offline` |
| `.../reset_reason/state` | Reden van de laatste start, bv. `Exception 28`, `Hardware watchdog`, `Power On` |
| `.../crash_count/state` | Aantal crashes kort na elkaar |
| `.../safe_mode/state` | `ON` / `OFF` |
| `.../crash/state` | JSON met crash details (ook attributen van de Reset Reason sensor) |
| `.../wifi_rssi/state`, `.../uptime/state`, `.../free_heap/state` | WiFi signaal (dBm), uptime (s), vrij geheugen (bytes); elke minuut, diagnose-sensors in HA |
| `.../event` | Eenmalig per opstart, niet retained: `{"event":"boot"\|"crash"\|"safe_mode", ...}` |

> Waarden worden als integers verstuurd. Home Assistant past via de `value_template` de deling toe bij sensors met HA Auto Discovery.

---

## Webinterface

Open `http://{ip-adres}/` in een browser. Eén lichte pagina (opgeslagen in flash, ~18 KB) met:

| Pagina | Inhoud |
|--------|--------|
| `/` Dashboard | Live verbruik/teruglevering, grafiek, per fase (W, A, V), meterstanden, gas, netkwaliteit, **vandaag, gisteren en deze maand** (kWh, gas) en een grafiek van de **afgelopen 24 uur, 30 dagen of 12 maanden**, met CSV-export — ververst elke seconde |
| `/info` | Firmware, uptime, reset-reden, heap/fragmentatie, flash, WiFi (RSSI, IP, MAC), MQTT status en tellers, telegrammen en CRC fouten, langste loop-duur |
| `/settings` | Update interval, HA discovery en MQTT broker (host/poort/gebruiker/wachtwoord/topic) |
| `/files` | Bestandsbeheer LittleFS: lijst, bekijken, downloaden, uploaden, verwijderen |
| `/update` | Toont of er een nieuwere GitHub release is, en firmware update via `.bin` upload met voortgangsbalk |

De pagina haalt zelf data op via `/api/*`; de ESP rendert geen HTML. De webserver is asynchroon, dus de P1 uitlezing en MQTT (ook op 1 seconde) lopen gewoon door terwijl de pagina open staat.

`curl http://{ip}/` geeft nog steeds `Ok - P1Meter v…` terug; alleen browsers krijgen het dashboard.

**Wachtwoord:** stel op `/settings` → *Beveiliging* een wachtwoord in (8–32 tekens, gebruiker `admin`). Dan zijn de pagina's en alle acties (herstart, instellingen, upload, bestanden) beveiligd, en geldt het wachtwoord na een herstart ook voor Arduino OTA. Zolang er geen wachtwoord is, toont elke pagina een oranje waarschuwing. Vergeten? Installeer dan opnieuw via USB met "wissen".

**Bescherming tegen andere websites (CSRF):** acties die iets wijzigen werken alleen met **POST** en de header `X-P1-Request: 1`. Een andere website kan die header niet meesturen, dus een kwaadaardige pagina kan de P1 meter niet via je browser aansturen. De webinterface doet dit vanzelf; voor scripts en Home Assistant zie de voorbeelden hieronder. Alleen-lezen aanroepen (`/telegram`, `/api/live`, `/version`, `/interval`, `/update/check`) werken gewoon met GET.

**Vandaag, gisteren en de afgelopen 24 uur.** De dag- en uurgrenzen komen uit de **klok van de meter**, dus er is geen internet of tijdserver nodig. De P1 meter bewaart de meterstanden aan het begin van de dag en van elk uur (~450 bytes RAM) en schrijft ze één keer per uur naar `/history.bin`, direct na een telegram, zodat er geen telegram gemist wordt. Na een herstart gaat "Vandaag" verder vanuit dat bestand. Uren waarin de P1 meter uit stond blijven leeg; bij een andere meter (tellers lager) begint het tellen opnieuw.

Voor de grafieken van 30 dagen en 12 maanden bewaart de P1 meter ook de standen aan het begin van elke dag (laatste 32) en elke maand (laatste 13) in `/hist-days.bin` en `/hist-months.bin`: geen RAM, één keer per dag geschreven. **CSV** op het dashboard (of `/api/history.csv`) geeft verbruik, teruglevering, netto en gas per dag en per maand; `complete` is 0 voor de lopende periode of een periode die niet helemaal gemeten is.

**Gasmeter op elk M-Bus kanaal.** De gasmeter wordt automatisch gevonden op kanaal 1 t/m 4 (`0-n:24.1.0` type 003), bijvoorbeeld kanaal 2 na vervanging van de gasmeter. Een watermeter (type 007) wordt genegeerd. `/info` toont het kanaal als het niet 1 is.

### Extra API endpoints

| Methode | Endpoint | Omschrijving |
|---------|----------|-------------|
| `GET` | `/api/live` | Actuele waarden (compact JSON) |
| `GET` | `/api/info` | Device info en statistieken |
| `GET` / `POST` | `/api/settings` | Instellingen lezen / wijzigen (alleen meegestuurde velden) |
| `POST` | `/api/reset?mode=settings` | Fabrieksreset: instellingen wissen, WiFi en geschiedenis blijven (herstart) |
| `POST` | `/api/reset?mode=all` | Alles wissen, ook WiFi; de P1 meter start zijn instelnetwerk |
| `GET` | `/api/history/long` | Standen aan het begin van de laatste 32 dagen en 13 maanden |
| `GET` | `/api/history.csv` | Verbruik per dag en per maand als CSV |
| `GET` | `/api/history` | Meterstanden aan het begin van vandaag, totalen van gisteren en de standen aan het begin van de laatste 25 uur |
| `GET` | `/api/raw` | Ruw telegram (debug): eerst `202` terwijl het volgende geldige telegram wordt opgevangen, daarna `200` met de tekst. `?free=1` geeft het geheugen vrij |
| `GET` | `/api/fs/list` | Bestanden op LittleFS |
| `GET` | `/api/fs/file?path=/x[&download=1]` | Bestand bekijken / downloaden |
| `POST` | `/api/fs/upload` | Bestand uploaden (multipart) |
| `POST` | `/api/fs/delete` | Bestand verwijderen (`path=`) |

---

## Storingslogboek

De meter houdt zelf een lijst bij van de laatste (maximaal 10) **lange stroomstoringen**: wanneer elke storing eindigde en hoe lang hij duurde. De P1 meter leest die lijst uit:

- **`/info`:** het blok *Stroomstoringen (lang)*, nieuwste eerst.
- **Home Assistant:** sensor **Last Power Failure** (een tijdstip, bijvoorbeeld "3 dagen geleden"), met de hele lijst als attributen (`count`, `last_duration_s`, `failures`). Verschijnt zodra de meter de lijst stuurt.
- **MQTT:** `.../last_power_failure/state` (ISO-tijd, bijv. `2027-01-02T18:19:41+01:00`) en `.../power_failures` (JSON), allebei retained en alleen verstuurd als de lijst verandert.

Korte onderbrekingen telt de meter alleen (*Short Power Outages*), die staan niet in de lijst. De lijst zit in de meter zelf, dus na een herstart van de P1 meter is hij direct weer compleet.

## Back-up, terugzetten en fabrieksreset

Op `/settings` → **Back-up en reset**:

| Knop | Wat het doet |
|---|---|
| **Instellingen exporteren** | Downloadt `p1meter-settings-<naam>-<datum>.json`: MQTT broker (zonder wachtwoord), interval, opties en waarschuwingsgrenzen |
| **Importeren** | Zet zo'n bestand terug. Wachtwoorden en WiFi staan er niet in en blijven ongewijzigd. Vink *Apparaatnaam ook overnemen* alleen aan als het nieuwe bordje het oude vervangt |
| **Instellingen wissen** | Alles terug naar standaard (MQTT, waarschuwingen, wachtwoord, opties). **WiFi en geschiedenis blijven**, dus de P1 meter blijft bereikbaar op hetzelfde adres; kan veilig op afstand |
| **Alles wissen** | Ook WiFi, geschiedenis en bestanden. Daarna start de P1 meter een eigen WiFi-netwerk om opnieuw in te stellen, dus **je moet in de buurt zijn** |

De apparaatnaam en het Home Assistant apparaat-ID blijven altijd bewaard, zodat Home Assistant de P1 meter na het opnieuw instellen herkent.

Overstappen naar een nieuw bordje (bijvoorbeeld van ESP8266 naar ESP32-C3): exporteer op het oude, installeer het nieuwe, verbind het met WiFi, importeer met *Apparaatnaam ook overnemen* aangevinkt en vul het MQTT-wachtwoord in.

> Een nieuw bordje heeft een eigen chip-ID, dus Home Assistant ziet het als **nieuw apparaat**. Kies de nieuwe sensors in het Energie-dashboard en verwijder daarna het oude apparaat (de oude statistieken blijven bewaard).

## Crash bewaking en veilige modus

Bedoeld voor beheer op afstand: als er iets misgaat wil je het weten, en de ESP moet bereikbaar blijven.

**Crash-info.** Bij een crash (exception, watchdog, panic) legt de ESP de reden, de fout-adressen, de uptime, het vrije geheugen en de tijd van de meter vast in RTC geheugen. Na de herstart zie je dat op `/info` (kaart *Stabiliteit*) en in Home Assistant. Een stroomonderbreking wist deze info.

> De adressen (`epc1`, `stack`) zijn te vertalen naar regels code met de **ESP Exception Decoder** en het `.elf` bestand van precies die build. Bewaar daarom bij elke release de `.elf` (Arduino IDE: *Sketch → Export Compiled Binary* zet die in de `build` map).

**Veilige modus.** Crasht de ESP 3 keer kort na elkaar (binnen 2 minuten na het opstarten), dan start hij in veilige modus:
- wél: WiFi, alle webpagina's, `/update`, Arduino OTA, MQTT status
- niet: P1 uitlezing, MQTT data, HA discovery

Zo kun je een foute firmware altijd op afstand vervangen. Een normale herstart (`/restart` of de knop op `/info`) start weer in normale modus. Met `/restart?safe=1` kun je zelf in veilige modus starten.

**MQTT last will.** Valt de ESP weg (crash, stroom, WiFi), dan zet de broker `.../status` op `offline`. Alle P1 sensors in HA gaan dan op *niet beschikbaar* in plaats van de laatste waarde te blijven tonen. De diagnose-sensors (*Reset Reason*, *Crash Count*, *Safe Mode*) blijven zichtbaar.

**WiFi.** Bij verlies van WiFi probeert de ESP elke minuut opnieuw te verbinden en herstart hij na 30 minuten zonder WiFi.

### Home Assistant voorbeelden

Herstart via de API (pas het IP-adres aan):

```yaml
rest_command:
  p1meter_restart:
    url: "http://192.168.1.50/restart"
    method: post
    headers:
      X-P1-Request: "1"
    # alleen nodig als je een wachtwoord hebt ingesteld:
    username: admin
    password: !secret p1meter_password
```

Automatisch herstarten uit veilige modus, maximaal één keer per uur (anders kan een foute firmware blijven rondgaan: herstart → 3 crashes → veilige modus → herstart ...):

```yaml
automation:
  - alias: "P1 meter: herstart uit veilige modus"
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
          message: "P1 meter in veilige modus na crash: {{ states('sensor.p1_meter_reset_reason') }}. Herstart..."
      - service: rest_command.p1meter_restart
```

Melding bij elke crash (via het MQTT event):

```yaml
automation:
  - alias: "P1 meter: crash melding"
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

Melding als de meter offline is:

```yaml
automation:
  - alias: "P1 meter: offline"
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_actual_power_consumption
        to: "unavailable"
        for: "00:05:00"
    action:
      - service: notify.notify
        data:
          message: "P1 meter is al 5 minuten offline"
```

> De entity-namen hangen af van je HA installatie; controleer ze onder *Instellingen → Apparaten → P1 Meter*. Zonder ingesteld wachtwoord laat je `username` en `password` weg uit de `rest_command`.

---

## REST API

De ESP biedt een HTTP API op poort 80.

**Basis-URL:** `http://{ip-adres}/{endpoint}`

### Overzicht endpoints

> Sinds 2.12.0 zijn de acties (`POST`) alleen bereikbaar met de header `X-P1-Request: 1`, en met login als er een wachtwoord is ingesteld. Een oude `GET` op zo'n adres geeft `405` met uitleg.

| Methode | Endpoint | Omschrijving |
|---------|----------|-------------|
| `GET` | `/` | Status + versienummer |
| `GET` | `/version` | Alleen versienummer |
| `POST` | `/restart` | Herstart de ESP (normale modus, ook vanuit veilige modus). `?safe=1` = herstart in veilige modus |
| `POST` | `/haon` | HA Auto Discovery inschakelen |
| `POST` | `/haoff` | HA Auto Discovery uitschakelen |
| `GET` | `/interval` | Huidig update interval opvragen |
| `POST` | `/interval/set?seconds={n}` | Update interval instellen |
| `POST` | `/mqtt?server={ip}` | MQTT server bijwerken |
| `GET` | `/telegram` | Laatste telegram als JSON |
| `GET` | `/update` | Web firmware updater pagina |
| `GET` | `/update/check` | Huidige versie en GitHub repo als JSON |
| `POST` | `/update/upload` | Firmware uploaden als .bin bestand |

---

### `GET /`

**Response:**
```
Ok - P1Meter v2.7.0
```

---

### `GET /version`

Handig voor scripts of automatische update checks.

**Response:**
```
2.7.0
```

---

### `POST /restart`

Herstart de ESP na 5 seconden.

**Response:**
```
Server is restarting in 5 seconds, restarting can take up to 1 minute...
```

```bash
curl -X POST -H "X-P1-Request: 1" http://192.168.1.x/restart
```

---

### `POST /haon`

Schakelt Home Assistant Auto Discovery **in**. Stuurt direct de config-berichten naar MQTT. Opgeslagen in EEPROM.

**Response:**
```
Ok - HA Discovery is on
```

```bash
curl -X POST -H "X-P1-Request: 1" http://192.168.1.x/haon
```

---

### `POST /haoff`

Schakelt Home Assistant Auto Discovery **uit**. Stuurt lege retained berichten zodat HA de sensors verwijdert. Opgeslagen in EEPROM.

**Response:**
```
Ok - HA Discovery is off
```

```bash
curl -X POST -H "X-P1-Request: 1" http://192.168.1.x/haoff
```

---

### `GET /interval`

Geeft het huidige update interval terug.

**Response:**
```
Update interval: 5000 ms (5.0 sec)
```

```bash
curl http://192.168.1.x/interval
```

---

### `POST /interval/set?seconds={n}`

Stelt het update interval in. Werkt **direct zonder herstart** en wordt opgeslagen in EEPROM.

**Parameters:**

| Parameter | Verplicht | Waarde |
|-----------|-----------|--------|
| `seconds` | Ja | 1 t/m 3600 |

**Response (success):**
```
Update interval set to 5 seconds. No restart needed.
```

**Foutmeldingen:**

| Input | Response |
|-------|----------|
| `?seconds=0` | `Invalid value: minimum is 1 second. The P1 meter sends at most 1 telegram per second.` |
| `?seconds=abc` | `Invalid value: 'abc' is not a number.` |
| `?seconds=9999` | `Invalid value: maximum is 3600 seconds (1 hour).` |

```bash
curl -X POST -H "X-P1-Request: 1" "http://192.168.1.x/interval/set?seconds=5"   # 5 seconden
curl -X POST -H "X-P1-Request: 1" "http://192.168.1.x/interval/set?seconds=1"   # maximale snelheid
curl -X POST -H "X-P1-Request: 1" "http://192.168.1.x/interval/set?seconds=60"  # standaard
```

> De instelling blijft actief na een herstart. Na een verse flash geldt de standaard uit `variables.h` (60 seconden).

---

### `POST /mqtt?server={ip}`

Werkt het MQTT server-adres bij, slaat het op in EEPROM en herstart de ESP automatisch.

**Parameters:**

| Parameter | Verplicht | Omschrijving |
|-----------|-----------|-------------|
| `server` | Ja | IP-adres of hostname van de MQTT broker |

**Response (success):**
```
MQTT server updated successfully!
```

```bash
curl -X POST -H "X-P1-Request: 1" "http://192.168.1.x/mqtt?server=192.168.1.20"
```

---

### `GET /telegram`

Geeft het meest recent ontvangen en geverifieerde telegram terug als JSON. Wordt bijgewerkt bij elke succesvolle CRC-check en direct uit RAM geserveerd (sinds v2.8.0 niet meer elke cyclus naar flash geschreven).

> Sinds v2.8.0 is `rawtelegram` standaard leeg (`[]`) om 4 KB RAM te besparen. Het wordt alleen gevuld in de 5 minuten nadat je een ruw telegram hebt opgevraagd via `/api/raw` of de knop **Ruw telegram ophalen** op `/info`.

**Response (voorbeeld):**
```json
{
  "device": {
    "ip_address": "192.168.1.50",
    "dsrm_version": "50",
    "dsrm_timestamp": "250101120000W",
    "dsrm_equipment_id": "E0000000000000000"
  },
  "readings": {
    "consumption_low_tarif":  { "value": 1234.567, "unit": "kWh" },
    "consumption_high_tarif": { "value": 2345.678, "unit": "kWh" },
    "return_low_tarif":       { "value": 100.000,  "unit": "kWh" },
    "return_high_tarif":      { "value": 200.000,  "unit": "kWh" }
  },
  "actuals": {
    "actual_consumption": { "value": 1.234, "unit": "kW" },
    "actual_return":      { "value": 0.000, "unit": "kW" },
    "tarif": 2
  },
  "l1": {
    "power":        { "value": 0.800, "unit": "kW" },
    "power_return": { "value": 0.000, "unit": "kW" },
    "current":      { "value": 3,     "unit": "A"  },
    "voltage":      { "value": 233,   "unit": "V"  }
  },
  "l2": { "...": "..." },
  "l3": { "...": "..." },
  "gas": {
    "gas_delivered":    { "value": 987.654, "unit": "m3" },
    "gas_equipment_id": "G0000000000000000",
    "gas_meter_type":   "003"
  },
  "status": {
    "short_power_outage": 3,
    "long_power_outage":  1,
    "short_power_drops":  0,
    "short_power_peaks":  0
  },
  "rawtelegram": [
    "/XMX5LGBBLA4415650678",
    "...",
    "!ABCD"
  ]
}
```

```bash
curl http://192.168.1.x/telegram
```

**Gebruik in Home Assistant (RESTful sensor):**
```yaml
sensor:
  - platform: rest
    name: P1 Telegram
    resource: http://192.168.1.x/telegram
    json_attributes:
      - readings
      - actuals
      - l1
      - l2
      - l3
      - gas
    value_template: "{{ value_json.device.dsrm_timestamp }}"
```

---

### `GET /update/check`

Geeft de huidige versie en de GitHub repo terug. De ESP maakt zelf geen verbinding met GitHub.

**Response:**
```json
{
  "success": true,
  "current": "2.8.0",
  "repo": "wpbezemer/esp8266_p1meter",
  "free_heap": 17984
}
```

```bash
curl http://192.168.1.x/update/check
```

---

## Home Assistant Auto Discovery

> 📘 **[Home Assistant handleiding](docs/home-assistant.nl.md)**: Energie-dashboard, dynamische prijzen, evcc en automations, stap voor stap.

Wanneer HA Discovery ingeschakeld is, publiceert de ESP automatisch MQTT config-berichten zodat alle sensors direct in Home Assistant verschijnen — zonder handmatige YAML configuratie.

**Inschakelen:**
- Via de configuratiepagina van WiFiManager bij eerste setup
- Of achteraf via de API: `POST /haon` (of de instellingenpagina)

**Uitschakelen:**
- Via de API: `POST /haoff` — stuurt lege retained berichten zodat HA de sensors verwijdert

De sensors verschijnen in Home Assistant onder het device **"P1 Meter"**. Alle sensors zijn aan hetzelfde device gekoppeld, inclusief de update status sensors.

**Automatisch geconfigureerde sensor-types:**

| Type | HA device_class | HA state_class | Eenheid |
|------|----------------|----------------|---------|
| Vermogen | `power` | `measurement` | kW |
| Stroom | `current` | `measurement` | A |
| Spanning | `voltage` | `measurement` | V |
| Energie | `energy` | `total_increasing` | kWh |
| Gas | `gas` | `total_increasing` | m³ |
| Tarief, ID's, datum | — | — | — |
| Firmware (update entiteit) | `firmware` | — | versie |
| Reset Reason, Crash Count, Safe Mode | diagnose | — | — |

---

## JSON Telegram endpoint

Zie `GET /telegram` in de REST API sectie hierboven.

---

## OTA updates

### Via Arduino IDE

1. Ga naar **Tools → Port**
2. Onder **Network ports** verschijnt `p1meter at 192.168.x.x`
3. Selecteer die poort
4. Upload zoals normaal — de IDE vraagt om het OTA wachtwoord

**Werkt het device niet in de lijst?**
- Controleer of je PC op hetzelfde netwerk/VLAN zit als de ESP
- Op Windows kan de firewall mDNS blokkeren — voeg een inbound rule toe voor UDP poort 5353 en 8266
- Als alternatief: gebruik `espota.py` via de command line

**Via command line (`espota.py`):**
```bash
python "C:\...\tools\espota.py" -i 192.168.1.x -p 8266 -a admin -f firmware.bin
```

`espota.py` is te vinden in `%APPDATA%\Arduino15\packages\esp8266\hardware\esp8266\{versie}\tools\`

**OTA poort:** `8266`  
**Hostname:** `p1meter` (aanpasbaar via `HOSTNAME` in `variables.h`)  
**Wachtwoord:** instelbaar via `OTA_PASSWORD` in `variables.h` — standaard `admin`, **verander dit**

---

## Firmware update via web

Navigeer naar `http://{ip-adres}/update` voor de web updater. Deze pagina biedt:

### Versiecheck
De pagina vraagt **vanuit je browser** de laatste release op bij de GitHub API (`api.github.com/repos/{GITHUB_USER}/{GITHUB_REPO}/releases/latest`). Is die nieuwer, dan krijg je een downloadknop voor de `.bin` uit de release en een link naar de release notes. De ESP zelf maakt geen verbinding met GitHub — dat scheelt heap (geen BearSSL/HTTPS op de ESP) en er is geen proxy zoals githack meer nodig.

Hang bij een release het gecompileerde bestand als asset (bijvoorbeeld `firmware.bin`) aan de GitHub release; de versie wordt uit de tag gehaald (`v2.8.0` of `2.8.0`).

### Update via .bin bestand
Upload een lokaal gecompileerd of gedownload `.bin` bestand. Exporteer dit vanuit Arduino IDE via **Sketch → Export Compiled Binary**. De pagina toont een voortgangsbalk en herlaadt zodra de ESP terug is.

> Sinds v2.8.0 zijn de automatische versiecheck op de ESP, auto-update, de "download van GitHub" knop en de MQTT/HA sensors `update_available` en `latest_version` verwijderd. Bij de eerste MQTT verbinding ruimt v2.8.0 de oude retained berichten van die twee sensors op. `version.json` wordt alleen nog gebruikt door apparaten die v2.7 of ouder draaien.

---

## Meerdere P1 meters in één netwerk

Elke P1 meter heeft een eigen **apparaatnaam**. Die wordt gebruikt voor het adres (`http://<naam>.local/`), de MQTT verbinding, Arduino OTA en de naam in je router.

- **Nieuwe installatie:** automatisch uniek, bijvoorbeeld `p1meter-9f4ac7` (met de chip ID). Ook het MQTT root topic (`homeassistant/sensor/p1meter-9f4ac7`) en het apparaat in Home Assistant (*P1 Meter 9f4ac7*) zijn dan uniek.
- **Bestaande installatie (van vóór 2.13.0):** houdt de naam `p1meter`, het root topic en het apparaat *P1 Meter* in Home Assistant, zodat je sensors en hun geschiedenis blijven.
- **Wijzigen:** `/settings` → *Apparaat*. De P1 meter herstart daarna.

> Het MQTT topic voor de firmware update melding volgt het root topic: `{root}/firmware/latest`. Heeft een apparaat een ander root topic, pas dan het topic in de Home Assistant automation aan (of maak er een per apparaat).

## DSMR netwerkpoort (Home Assistant zonder MQTT)

De P1 meter kan de ruwe telegrammen ook doorgeven via een netwerkpoort, zoals een "ser2net" P1 lezer. Dan werkt de standaard **DSMR Slimme Meter** integratie van Home Assistant, ook zonder MQTT broker. Andere tools die een P1 netwerkpoort lezen (zoals DSMR-reader) werken op dezelfde manier.

1. Zet op `/settings` **DSMR netwerkpoort** aan (poort `8088`, in te stellen met `DSMR_TCP_PORT` in `variables.h`).
2. Home Assistant: **Instellingen → Apparaten en diensten → Integratie toevoegen → DSMR Slimme Meter**.
3. Kies **Netwerk**, vul het IP-adres van de P1 meter in en poort **8088**. DSMR versie: **5** (Nederland) of **5B** (België).

MQTT en de DSMR poort kunnen tegelijk aan staan. Maximaal 2 gelijktijdige verbindingen; een verbinding die de data niet bijhoudt wordt verbroken, zodat de P1 uitlezing nooit blokkeert.

## JSON topic

Zet op `/settings` **JSON topic** aan. Na elke update met wijzigingen stuurt de P1 meter dan ook één bericht op `{root}/json` (niet retained) met alle waarden in echte eenheden: `power_w` (netto, negatief bij teruglevering), `energy_import_kwh`, `energy_import_t1_kwh`, …, per fase `l1_power_import_w`, `l1_current_a`, `l1_voltage_v`, gas `gas_m3` en de storingstellers. Bij een 1-fase meter vallen L2/L3 weg, zonder gasmeter het gas; Belgische meters krijgen er `average_demand_quarter_w` en `max_demand_month_w` bij. De losse topics blijven gewoon werken.

Handig voor Node-RED, InfluxDB en Telegraf (`mqtt_consumer` met `data_format = "json"`, zie de Engelse README voor een voorbeeld).

## HomeWizard-compatibele API

Veel tools kunnen al lokaal een HomeWizard P1 meter uitlezen (API v1). Zet op `/settings` **HomeWizard-compatibele API** aan, dan antwoordt de P1 meter in hetzelfde formaat op `GET /api` (apparaatinfo) en `GET /api/v1/data` (actuele waarden).

- **evcc:** meter template *HomeWizard P1*, host = IP-adres van de P1 meter.
- **Home Assistant:** de integratie *HomeWizard Energy* vindt de P1 meter via mDNS (na een herstart), of voeg hem toe met het IP-adres.
- Alleen-lezen en zonder login, net als het echte apparaat. Standaard uit.

> Dit is een onafhankelijke, compatibele implementatie van de openbaar gedocumenteerde lokale HomeWizard API (v1), voor uitwisselbaarheid. Niet verbonden aan of goedgekeurd door HomeWizard. API v2 (met token) wordt niet ondersteund.

## Waarschuwing bij overbelasting en capaciteitstarief

Stel grenzen in op `/settings` → **Waarschuwingen** (standaard allebei uit):

| Waarschuwing | Grens | Aan | Uit |
|---|---|---|---|
| **Overbelasting per fase** | Max. stroom in A, bijv. 25 bij een 3×25 A aansluiting | een fase zit 10 s op of boven de grens | 30 s minstens 1 A onder de grens |
| **Capaciteitstarief** (België) | Max. kwartiergemiddelde in kW | het kwartiergemiddelde zit 10 s op of boven de grens | 30 s onder 95 % van de grens |

De stroom per fase is de hoogste van wat de meter meldt (vaak hele ampères) en vermogen ÷ spanning (verbruik + teruglevering), wat ook decimalen geeft. Een korte piek, zoals een motor die aanslaat, telt niet.

- **Dashboard:** een rode melding bovenaan, en een balkje per fase (groen, oranje vanaf 80 %, rood op de grens).
- **Home Assistant:** binary sensors **Overload** en **Capacity Warning** (device class *problem*), alleen als de grens is ingesteld. MQTT: `.../overload/state` en `.../capacity_warning/state` (`ON`/`OFF`, retained).
- **`/info`:** status, grens, hoe vaak het sinds de start gebeurde en de laatste keer (metertijd).

> ⚠️ De **capaciteitstarief-waarschuwing is nog niet getest op een echte Belgische meter** (wel gebouwd en getest met voorbeeldtelegrammen). Feedback is welkom in een issue, met een ruw telegram van `/info`.

## Belgische meters

De firmware leest ook de velden van Belgische (Fluvius) meters:

| Topic | Omschrijving | Eenheid |
|-------|-------------|---------|
| `.../average_demand_quarter/state` | Huidig kwartiergemiddelde (capaciteitstarief) | W (÷1000 = kW) |
| `.../capacity_warning/state` | `ON`/`OFF` als het kwartiergemiddelde boven je grens zit (**niet getest** op een echte meter) | — |
| `.../max_demand_month/state` | Hoogste kwartierpiek deze maand | W (÷1000 = kW) |

Ook het gas (`0-n:24.2.3`), de versie (`0-0:96.1.4`) en de gasmeter ID (`0-n:96.1.1`) van Belgische meters worden gelezen. De capaciteitsvelden verschijnen pas (in MQTT, Home Assistant, het dashboard en `/telegram`) als de meter ze stuurt; op Nederlandse meters zie je ze dus niet.

> Let op: op Belgische meters betekent tarief 1 *dag* en 2 *nacht*, in Nederland is 1 *laag* en 2 *normaal*.

## Update melding in Home Assistant

De ESP8266 heeft te weinig geheugen voor een HTTPS verbinding met GitHub. Daarom doet Home Assistant de versiecheck en geeft het resultaat via MQTT door. De P1 meter verschijnt dan in HA onder **Instellingen → Updates** zodra er een nieuwe versie is, met een link naar de release. Ook `/update` en `/info` laten de versie zien die HA doorgaf.

Hoe het werkt:
- De ESP meldt een **update entiteit** "P1 Meter Firmware" aan (HA discovery moet aan staan) en publiceert zijn eigen versie op `{root}/firmware/state`.
- Home Assistant vraagt elke 6 uur bij GitHub de nieuwste release op en zet die versie (retained) op `{root}/firmware/latest`.
- Installeren gaat zoals altijd via `/update` op de P1 meter: downloaden en uploaden.

Zet dit in `configuration.yaml` (pas het topic aan als je een ander root topic gebruikt) en herstart Home Assistant:

```yaml
rest:
  - resource: https://api.github.com/repos/wpbezemer/esp8266_p1meter/releases/latest
    scan_interval: 21600   # elke 6 uur
    sensor:
      - name: P1 meter nieuwste firmware
        unique_id: p1meter_nieuwste_firmware
        value_template: "{{ value_json.tag_name | replace('v', '') }}"

automation:
  - alias: "P1 meter: nieuwste firmware versie naar MQTT"
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_nieuwste_firmware
      - platform: homeassistant
        event: start
    condition:
      - condition: template
        value_template: "{{ states('sensor.p1_meter_nieuwste_firmware') not in ['unknown', 'unavailable', ''] }}"
    action:
      - service: mqtt.publish
        data:
          topic: homeassistant/sensor/p1meter/firmware/latest
          payload: "{{ states('sensor.p1_meter_nieuwste_firmware') }}"
          retain: true
```

Een melding op je telefoon bij een nieuwe versie (optioneel):

```yaml
automation:
  - alias: "P1 meter: firmware update beschikbaar"
    trigger:
      - platform: state
        entity_id: update.p1_meter_firmware
        to: "on"
    action:
      - service: notify.notify
        data:
          message: "Nieuwe P1 meter firmware: v{{ state_attr('update.p1_meter_firmware', 'latest_version') }}. Installeer via http://p1meter.local/update"
```

> Controleer de entity-namen onder *Instellingen → Apparaten → P1 Meter*. Met een ESP32-C3 kan de ESP de check later zelf doen en met één klik installeren; voor de ESP8266 is dit de manier.

## Tests

`tests/` bevat tests die op een gewone computer draaien (g++ en Python 3). Ze gebruiken de echte functies uit de firmware en controleren:

- de uitlezing van een Nederlands en een Belgisch telegram (alle waarden, capaciteitstarief, gas)
- CRC: beschadigde telegrammen worden geteld en overgeslagen, lange regels houden de CRC geldig
- de DSMR netwerkpoort en het ruwe telegram: byte voor byte gelijk aan wat de meter stuurt
- de crash bewaking (crash-reeks, veilige modus, herstart, stabiel)
- de apparaat identiteit (bestaande installatie houdt haar naam, nieuwe krijgt een unieke)

```bash
python3 tests/run_tests.py
```

De GitHub Action draait de tests bij elke push, vóór het compileren. Faalt een test, dan wordt er niet gebouwd en geen release gemaakt.

## Een release maken

De GitHub Action `.github/workflows/firmware.yml` compileert de firmware bij elke push en pull request (compileerfouten zie je direct op GitHub). Een release gaat zo:

1. Verhoog `APPVERSION` in `esp8266_p1meter/settings.h` en voeg een kopje `## X.Y.Z` toe aan `RELEASE_NOTES.md`.
2. Merge naar `master`. De Action bouwt de firmware en werkt de installatiepagina bij.
3. Maak op GitHub een release: **Releases → Draft a new release → Choose a tag:** `vX.Y.Z` (*Create new tag on publish*, target `master`) → **Publish release**. De Action controleert dat de tag gelijk is aan `APPVERSION` en hangt `firmware.bin` en `firmware.elf` aan de release. Laat je de beschrijving leeg, dan vult hij de release notes in.

Eenmalig nodig: **Settings → Pages → Build and deployment → Source: GitHub Actions**.

De release-build bevat nooit `secrets.h` (die staat niet in git).

## Debug modus

Standaard is alle Serial output uitgeschakeld in productie. Schakel in via `variables.h` of bovenaan het `.ino` bestand:

```cpp
#define DEBUG 1  // 0 = uit (productie), 1 = aan (ontwikkeling)
```

Met `DEBUG 1` verschijnt in de Serial monitor (115200 baud):
- MQTT publish per topic
- Delta detection — hoeveel topics verstuurd per cyclus
- WiFi en MQTT reconnect pogingen
- CRC validatie per telegram

---

## Instellingen aanpassen

De meeste instellingen staan in `variables.h` en worden eenmalig bij het flashen ingesteld. Het update interval, HA discovery en de MQTT instellingen zijn daarna ook via `/settings` of de API aan te passen.

| Instelling | Standaard | Omschrijving |
|-----------|-----------|-------------|
| `DEBUG` | `0` | Zet op `1` voor Serial output tijdens ontwikkeling |
| `UPDATE_INTERVAL` | `60000` (60 sec) | Standaard interval bij eerste flash — daarna via `/interval/set` |
| `WIFI_RECONNECT_INTERVAL` | 1 minuut | Wachttijd tussen extra WiFi reconnect-pogingen |
| `WIFI_RESTART_AFTER` | 30 minuten | Herstart als WiFi zo lang weg is |
| `WIFI_AP_PASSWORD` | leeg | Wachtwoord voor het setup access point (min. 8 tekens). Leeg = open netwerk `ESP...` |
| `WEB_USER` / `WEB_PASS` | leeg | Standaard gebruikersnaam/wachtwoord als er op `/settings` niets is ingesteld. Liever: wachtwoord instellen op `/settings` |
| `MQTT_RECONNECT_INTERVAL` | `5000` (5 sec) | Wachttijd tussen MQTT reconnect-pogingen |
| `HOSTNAME` | `p1meter` | Naam voor installaties van vóór 2.13.0; nieuwe apparaten krijgen `p1meter-<chip id>`. Wijzigen kan op `/settings` |
| `MQTT_ROOT_TOPIC` | `homeassistant/sensor/p1meter` | MQTT root topic |
| `OTA_PASSWORD` | `admin` | Arduino OTA wachtwoord zolang er op `/settings` geen wachtwoord is ingesteld |
| `GITHUB_USER` | `wpbezemer` | GitHub gebruikersnaam (versie-melding op `/update`) |
| `GITHUB_REPO` | `esp8266_p1meter` | GitHub repository naam (versie-melding op `/update`) |

Instellingen in `settings.h` (buffergroottes, timeouts, versienummer) hoeven normaal niet aangepast te worden.

### EEPROM adresmap

| Adres | Grootte | Inhoud |
|-------|---------|--------|
| 0–63 | 64 bytes | MQTT hostname |
| 64–69 | 6 bytes | MQTT poort |
| 70–101 | 32 bytes | MQTT gebruikersnaam |
| 102–133 | 32 bytes | MQTT wachtwoord |
| 134–165 | 32 bytes | MQTT root topic |
| 166 | 1 byte | Instellingen beschikbaar vlag |
| 167 | 1 byte | HA Discovery aan/uit |
| 168–171 | 4 bytes | Update interval (ms) |
| 172 | 1 byte | DSMR netwerkpoort aan (`0xA5`) |
| 173 | 1 byte | Wachtwoord ingesteld (`0xA6`) |
| 174–206 | 33 bytes | Webwachtwoord |
| 207–238 | 32 bytes | Apparaatnaam (hostname) |
| 239 | 1 byte | Identiteit (`0xA7` uniek, `0xA8` oud/vast) |
| 240 | 1 byte | JSON topic aan (`0xA9`) |
| 241 | 1 byte | HomeWizard-compatibele API aan (`0xAA`) |

---

## Gerelateerde projecten

Zodra de P1 meter data naar Home Assistant stuurt via MQTT, kun je de data direct visualiseren met deze custom Lovelace cards:

| Project | Omschrijving |
|---------|-------------|
| [ha-energie-overzicht-card](https://github.com/wpbezemer/ha-energie-overzicht-card) | Totaaloverzicht van gridverbruik, solar productie en teruglevering — met SVG arc gauge, zelfvoorzieningsgraad en bronverdeling |
| [ha-energie-card-3fase](https://github.com/wpbezemer/ha-energie-card-3fase) | Detail per fase voor 3-fase meters — geanimeerde vermogenspijltjes, stroom, spanning en voortgangsbalk per fase (L1/L2/L3), inclusief historiek grafiek |

Beide cards ondersteunen HACS-installatie en werken direct met de MQTT topics die deze firmware publiceert.

---

## Release notes

Zie [RELEASE_NOTES.md](RELEASE_NOTES.md) voor een volledig overzicht per versie.

---

## Credits

Dit project is opgebouwd op het werk van velen. Zonder deze forks en bronnen had dit project niet bestaan:

| Project | Auteur | Bijdrage |
|---------|--------|---------|
| [esp8266_p1meter](https://github.com/fliphess/esp8266_p1meter) | fliphess | Origineel project — basis P1 uitlezing met SoftwareSerial |
| [esp8266_p1meter](https://github.com/daniel-jong/esp8266_p1meter) | daniel-jong | DSMR5.0 ondersteuning, overstap naar hardware UART voor stabiele 115200 baud |
| [esp8266_p1meter](https://github.com/wpbezemer/esp8266_p1meter) | wpbezemer | REST API, HA Auto Discovery, WiFiManager, web OTA updater, LittleFS telegram opslag |
| [P1-Meter-ESP8266](https://github.com/jantenhove/P1-Meter-ESP8266) | jantenhove | Vroege ESP8266 P1 implementatie |
| [P1-Meter-ESP8266-MQTT](https://github.com/neographikal/P1-Meter-ESP8266-MQTT) | neographikal | MQTT integratie |
| [Slimme meter uitlezen](http://gejanssen.com/howto/Slimme-meter-uitlezen/) | gejanssen.com | Uitgebreide documentatie over het DSMR P1 protocol |

---

*Licentie: GPL-3.0*
