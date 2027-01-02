# Release notes

Versienummer staat in `esp8266_p1meter/settings.h` (`APPVERSION`) en wordt bij elke firmware-wijziging verhoogd:

- **patch** (2.8.0 → 2.8.1): bugfix of kleine verbetering
- **minor** (2.8 → 2.9): nieuwe functie
- **major** (2 → 3): niet compatibel met de vorige versie (bijv. andere instellingen of MQTT topics)







## 2.20.0

- **Storingslogboek**: de laatste (max. 10) lange stroomstoringen die de meter zelf bijhoudt, met eindtijd en duur. Op `/info`, in Home Assistant als sensor **Last Power Failure** (tijdstip, met de lijst als attributen) en via MQTT `.../last_power_failure/state` en `.../power_failures`. Werkt ook als de regel langer is dan de regelbuffer.
- **Instellingen exporteren en importeren** op `/settings` → *Back-up en reset*: een JSON-bestand zonder wachtwoorden en WiFi, handig voor een nieuw bordje.
- **Fabrieksreset** zonder USB: *Instellingen wissen* (WiFi en geschiedenis blijven, veilig op afstand) of *Alles wissen* (ook WiFi; daarna ter plekke instellen). Naam en HA apparaat-ID blijven bewaard. API: `POST /api/reset?mode=settings|all`.
- Zonder MQTT broker (bv. na een reset) probeert de P1 meter niet meer te verbinden.
- Documentatie: beide README's en de Home Assistant handleiding bijgewerkt (nieuwe automation voor storingen).
- Tests: nieuwe `test_powerlog` (44 controles) en het uitlezen van een lange storingslog in `test_parse`.
- English: power failure log (sensor *Last Power Failure*), settings export/import, factory reset without USB.
## 2.19.0

- **Waarschuwing bij overbelasting per fase**: stel op `/settings` de max. stroom in (bijv. 25 A). Aan als een fase 10 s boven de grens zit, uit na 30 s minstens 1 A eronder. Stroom = hoogste van wat de meter meldt en vermogen ÷ spanning.
- **Waarschuwing capaciteitstarief** (België): grens voor het kwartiergemiddelde in kW. **Nog niet getest op een echte Belgische meter.**
- Dashboard: rode melding bovenaan en een belastingsbalkje per fase. `/info`: status, aantal keer en laatste keer.
- Home Assistant: binary sensors **Overload** en **Capacity Warning** (alleen als de grens is ingesteld); MQTT `.../overload/state` en `.../capacity_warning/state`.
- Tests: nieuwe `test_alarm` (41 controles): vertraging, korte pieken, herstelgrens, uitzetten, millis()-overloop.
- Kleine fix: de placeholder van het MQTT-wachtwoord wordt nu ook vertaald.
- English: overload warning per phase, capacity tariff warning (Belgium, not yet tested on a real meter), load bars, binary sensors in Home Assistant.
## 2.18.0

- **Gasmeter op elk M-Bus kanaal**: automatisch gevonden op kanaal 1 t/m 4 (type 003), bijvoorbeeld kanaal 2 na vervanging van de gasmeter. Voorheen zag je dan geen gas. Een watermeter wordt genegeerd. `/info` toont het kanaal als het niet 1 is.
- **Deze maand** op het dashboard, naast vandaag en gisteren.
- **Grafiek van 30 dagen en 12 maanden** naast de 24 uur (knoppen rechtsboven, keuze wordt onthouden).
- **CSV-export** van het verbruik per dag en per maand (`/api/history.csv`).
- Opslag: beginstanden per dag (32) en maand (13) in `/hist-days.bin` en `/hist-months.bin`, één keer per dag geschreven, geen extra RAM. Na de update is "deze maand" direct gevuld vanaf de beginstand van vandaag; de 30-dagengrafiek vult zich vanaf nu dag voor dag.
- Nieuwe API `GET /api/history/long`.
- **Live demo** op https://wpbezemer.github.io/esp8266_p1meter/demo/: de echte webinterface met een gesimuleerde meter (zonnepanelen, gas, 13 maanden geschiedenis). Wordt bij elke release opnieuw gemaakt uit de firmware-code.
- Tests: gas op kanaal 2 en 3, alleen een watermeter, oude meter zonder typeregel; dag/maand-records (127 controles in `test_history`).
- English: gas meter found on any M-Bus channel, "this month", 30-day and 12-month charts, CSV export.
## 2.17.0

- **Vandaag en gisteren** op het dashboard: verbruik, teruglevering, netto en gas. Bij een eerste dag staat erbij vanaf hoe laat er gemeten is.
- **Grafiek van de afgelopen 24 uur**: verbruik en teruglevering per uur, gas apart; aanwijzen toont de precieze waarden. Uren zonder gegevens blijven leeg.
- Dag- en uurgrenzen uit de klok van de meter (geen internet nodig), met zomer- en wintertijd. Opslag: ~450 bytes RAM en `/history.bin`, één keer per uur geschreven direct na een telegram.
- Nieuwe API `GET /api/history`.
- **Diagnose-sensors in Home Assistant**: WiFi signaal, uptime en vrij geheugen, elke minuut.
- Nieuwe host-test `test_history` (96 controles): middernacht, gisteren, ring van 25 uur, herstart, dag overgeslagen, zomer- en wintertijd, andere meter.
- English: today/yesterday and a 24-hour chart on the dashboard, `/api/history`, and WiFi/uptime/memory diagnostic sensors in Home Assistant.
## 2.16.0

- **JSON topic** (optional, `/settings`): all values in one MQTT message on `<root>/json`, in real units (kWh, W, V, A, m³). For Node-RED, InfluxDB and Telegraf. The separate topics keep working.
- **HomeWizard-compatible API** (optional, `/settings`): `GET /api` and `GET /api/v1/data` in the HomeWizard P1 (v1) format, plus mDNS announcement. Works with evcc, EV chargers, inverters and the HomeWizard Energy integration in Home Assistant. Read-only, no login, off by default.
- `/info` shows whether the JSON topic and the API are on.
- New host test `test_output` (58 checks): 3-phase, single-phase, Belgian meter, return delivery, escaping.
- Nederlands: optioneel een JSON topic (`{root}/json`) en een HomeWizard-compatibele lokale API (`/api/v1/data`), beide aan te zetten op `/settings`.
## 2.15.0

- **English web interface**: the language follows your browser (Dutch or English), with an **NL / EN** button to switch. Numbers and dates follow the language too.
- **English README** (`README.md`), with a new **"Works with"** section: Home Assistant, Domoticz, openHAB, Node-RED, ioBroker, Homey, DSMR-reader, InfluxDB/Grafana. The Dutch README is now `README.nl.md`.
- Installation page in Dutch and English.
- Info page: cards no longer overflow with long values.
- Nederlands: de webinterface is nu ook in het Engels (volgt de browser, knop NL / EN); README in het Engels met een "Works with" sectie, Nederlandse versie in `README.nl.md`.

## 2.14.0

- **WiFi instellen vanaf de installatiepagina (Improv Serial):** direct na het installeren kies je je WiFi netwerk op dezelfde pagina; geen gewissel meer naar het `ESP…` netwerk. De pagina linkt daarna naar de instellingen voor MQTT
- Alleen actief bij het opstarten zonder opgeslagen WiFi; na 20 seconden zonder contact start het setup netwerk als reserve
- ESP8266: de UART wordt pas na het WiFi deel geïnverteerd voor de P1 meter; ESP32-C3: Improv via de ingebouwde USB
- Tests: Improv protocol (35 controles)

## 2.13.0

- **Unieke naam per apparaat**, zodat meerdere P1 meters in één netwerk elkaar niet storen (MQTT client id, `.local` adres, Arduino OTA, Home Assistant apparaat en unique_id's)
  - Nieuwe installaties: automatisch `p1meter-<chip id>`, met een eigen root topic en HA apparaat *P1 Meter <chip id>*
  - Bestaande installaties houden `p1meter` en hun HA apparaat, zodat sensors en geschiedenis blijven
- Apparaatnaam wijzigen op `/settings` → *Apparaat*; `/info` toont de naam en de HA apparaat-ID
- De naam wordt ook als hostname aan de router doorgegeven

## 2.12.0

**Beveiliging** — let op: wijzigt de API
- **Wachtwoord instellen op `/settings`** (8–32 tekens, gebruiker `admin`), opgeslagen op de P1 meter. Geldt voor de webinterface, de API en (na herstart) Arduino OTA. Zonder wachtwoord toont elke pagina een waarschuwing
- **Bescherming tegen aanvallen via andere websites (CSRF):** acties werken alleen nog met POST en de header `X-P1-Request: 1`. De webinterface doet dit vanzelf
- **`/restart`, `/haon`, `/haoff`, `/interval/set` en `/mqtt` zijn nu POST** (een GET geeft 405 met uitleg). **Home Assistant `rest_command` aanpassen:** `method: post` en `headers: X-P1-Request: "1"` (zie README)
- Instellingenpagina: opslaan kan pas als alle huidige waarden geladen zijn (voorkomt dat een half geladen pagina iets uitzet)

## 2.11.0

- **ESP32-C3 ondersteuning (LOLIN C3 mini)** — *nog niet getest op hardware*: dezelfde firmware, gebouwd voor beide chips. P1 data op een eigen UART (`P1_RX_PIN`, standaard GPIO20 = plek van RX), zodat USB vrij blijft voor flashen en debug
- Release bevat nu `firmware.bin` (ESP8266) en `firmware-esp32c3.bin` (ESP32-C3); `/update` kiest automatisch het juiste bestand
- Installatiepagina herkent zelf of er een ESP8266 of ESP32-C3 is aangesloten
- Crash bewaking op de ESP32-C3: reden (ook brownout), uptime, geheugen en metertijd bij de crash
- `/info` toont de chip

## 2.10.0

- **DSMR netwerkpoort** (aan/uit op `/settings`, poort 8088): ruwe telegrammen voor de standaard DSMR integratie van Home Assistant, ook zonder MQTT. Max. 2 verbindingen, blokkeert de uitlezing nooit
- **Belgische meters**: kwartiergemiddelde en maandpiek (capaciteitstarief) als MQTT/HA sensors en op het dashboard; gas, versie en gasmeter ID van Fluvius meters. Verschijnen alleen als de meter ze stuurt
- Leeslogica en doorsturen getest met Nederlandse en Belgische voorbeeldtelegrammen

## 2.9.1

- Update-balk bovenaan elke pagina als er een nieuwere firmware is (volgens Home Assistant, of anders via de browser bij GitHub, 6 uur onthouden)

## 2.9.0

- Firmware update melding in Home Assistant: update entiteit "P1 Meter Firmware" (onder Instellingen → Updates). Home Assistant doet de versiecheck bij GitHub en zet de nieuwste versie op `{root}/firmware/latest`; de ESP zelf maakt geen HTTPS verbinding. YAML voorbeeld in de README.
- `/update` en `/info` tonen ook de nieuwste versie volgens Home Assistant
- Nieuwe instelling `HA_DISCOVERY_PREFIX` in `variables.h` (standaard `homeassistant`)

## 2.8.4

- `/info`: tijd van de meter in de sectie P1 meter (ook als `meter_time` in `/api/info`)

## 2.8.3

- Diagnose telegram-verlies op `/info`: telegrammen begonnen / afgesloten, gemiste seconden volgens de klok van de meter, en het kortste en langste interval tussen twee geldige telegrammen

## 2.8.2

- Compileert nu ook met ESPAsyncWebServer 3.11 en nieuwer (daar staan HTTP_GET/HTTP_POST in een eigen namespace en botsten ze met WiFiManager)
- Automatische build op GitHub (twee library-versies) en installatie via de browser

## 2.8.1

- Reserve WiFi via `secrets.h` (optioneel): heeft de ESP geen opgeslagen WiFi, dan verbindt hij daarmee in plaats van in het setup netwerk te blijven hangen
- `/info`: waarschuwing als de Flash Size van de build afwijkt van de chip (oorzaak van "gewiste" WiFi en MQTT instellingen na een update)

## 2.8.0

**Webinterface**
- Dashboard (live, elke seconde), device info, instellingen, bestandsbeheer (LittleFS) en firmware update in de browser
- Versie-melding op `/update` via de GitHub API, door de browser (de ESP maakt geen verbinding met GitHub)
- Ruw telegram op aanvraag voor debugging (`/api/raw`, knop op `/info`)
- Optionele login (`WEB_USER` / `WEB_PASS`)

**Stabiliteit en beheer op afstand**
- Crash bewaking: reden, adressen, uptime en metertijd van de laatste crash op `/info` en via MQTT
- Veilige modus na 3 crashes kort na elkaar; `/restart` start weer normaal, `/restart?safe=1` start in veilige modus
- MQTT last will op `{root}/status` (online/offline), HA sensors worden "niet beschikbaar" als de meter wegvalt
- Diagnose sensors in HA: Reset Reason, Crash Count, Safe Mode; event op `{root}/event`
- WiFi herstel elke minuut, herstart na 30 minuten zonder WiFi
- Optioneel wachtwoord op het setup access point (`WIFI_AP_PASSWORD`)

**Optimalisaties**
- P1 poort wordt continu gelezen; het interval bepaalt alleen de MQTT publicatie (geen buffer-overloop bij lange intervallen)
- 500 ms tolerantie zodat een interval van 1 s geen telegrammen overslaat
- `/telegram` uit RAM in plaats van elke cyclus naar flash schrijven (flash slijtage)
- ~10 KB minder RAM: strings in flash, delta-detectie met hash, kleine regelbuffer (lange regels tellen wel mee voor de CRC), geen permanente telegram-buffers
- Grotere seriële buffer (2 KB) en MQTT buffer (1 KB)

**Bugfixes**
- HA discovery aan/uit schreef 5 bytes over het update interval heen in EEPROM; "uit" werd na herstart als "aan" gelezen
- `WiFi.disconnect()` wiste bij een WiFi-storing de opgeslagen WiFi gegevens
- Telegram buffer was 2 bytes te klein
- Blokkerende GitHub update en herstart in async callbacks (kon crashen)
- Afgebroken firmware upload blokkeerde de volgende upload
- Mislukte MQTT publish werd als verstuurd onthouden

**Verwijderd**
- Automatische versiecheck en auto-update op de ESP (githack, HTTPS op de ESP), HA sensors `update_available` en `latest_version` (worden automatisch opgeruimd)

## 2.7.0

- Zie de vorige README: REST API, HA discovery, web OTA updater, GitHub versiecheck
