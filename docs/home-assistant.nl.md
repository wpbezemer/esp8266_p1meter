# Home Assistant handleiding

🇬🇧 [English version](home-assistant.md) · [← README](../README.nl.md)

Deze handleiding brengt je van een werkende P1 meter naar een complete energie-opstelling in Home Assistant: het Energie-dashboard, dynamische prijzen, slim laden met evcc en handige automations. Alles blijft lokaal: geen cloud-account, geen abonnement.

- [1. De P1 meter koppelen](#1-de-p1-meter-koppelen)
- [2. Energie-dashboard](#2-energie-dashboard)
- [3. Dynamische energieprijzen](#3-dynamische-energieprijzen)
- [4. Slim laden met evcc](#4-slim-laden-met-evcc)
- [5. Automations](#5-automations)
- [6. Dashboard-kaarten](#6-dashboard-kaarten)
- [7. Problemen oplossen](#7-problemen-oplossen)

> **Namen van entiteiten.** De voorbeelden gebruiken de namen van een P1 meter die *P1 Meter* heet, bijvoorbeeld `sensor.p1_meter_actual_power_consumption`. Nieuwere apparaten heten *P1 Meter &lt;chip id&gt;*, dus jouw entiteit-ID's kunnen een extra deel hebben. Zoek ze op onder **Instellingen → Apparaten & diensten → MQTT → P1 Meter**.

---

## 1. De P1 meter koppelen

Er zijn drie manieren. Kies er **één**, anders krijg je dubbele sensors.

| | MQTT discovery (aanrader) | DSMR integratie | HomeWizard integratie |
|---|---|---|---|
| Nodig | een MQTT broker (Mosquitto add-on) | niets extra | niets extra |
| Snelheid | elke seconde | elke seconde | elke 5 seconden |
| Extra's | crash/veilige-modus sensors, firmware-update, overbelastingswaarschuwing, diagnose | standaard DSMR sensors | standaard HomeWizard sensors |
| Aanzetten | `/settings` → *Home Assistant discovery* | `/settings` → *DSMR poort*, dan de integratie toevoegen met `socket://p1meter.local:8088` | `/settings` → *HomeWizard API*, dan de integratie toevoegen |

### MQTT discovery in 3 stappen

1. **MQTT broker installeren**: Instellingen → Add-ons → *Mosquitto broker* → Installeren → Starten. Voeg de **MQTT** integratie toe als Home Assistant die aanbiedt.
2. **Gebruiker maken voor de P1 meter**: Instellingen → Personen → Gebruikers → Gebruiker toevoegen (bijvoorbeeld `p1meter`).
3. **Broker invullen op de P1 meter**: `/settings` → *MQTT broker*: het IP-adres van Home Assistant, poort `1883`, die gebruiker en dat wachtwoord. Zet *Home Assistant discovery* aan.

Binnen een minuut verschijnt het apparaat **P1 Meter** met alle sensors.

---

## 2. Energie-dashboard

Instellingen → Dashboards → **Energie** (of Instellingen → Energie):

| Onderdeel | Voeg deze sensors toe |
|---|---|
| **Netverbruik** | *Consumption Low Tariff* en *Consumption High Tariff* |
| **Teruglevering** | *Return Delivery Low Tariff* en *Return Delivery High Tariff* |
| **Gasverbruik** | *Gas Usage* |

De sensors staan al in kWh en m³ met de juiste state class, dus Home Assistant accepteert ze direct. De eerste staven verschijnen na ongeveer een uur.

**Vaste prijzen:** kies per sensor *Gebruik een statische prijs* en vul je tarief in (€/kWh, inclusief belastingen).
**Dynamische prijzen:** zie het volgende hoofdstuk.

> Zonnepanelen? Voeg je omvormer toe onder *Zonnepanelen*. Home Assistant berekent dan het eigen verbruik uit de omvormer en de P1 meter samen.

---

## 3. Dynamische energieprijzen

Met een dynamisch contract verandert de prijs elk uur (of elk kwartier). Home Assistant heeft ingebouwde integraties die die prijzen leveren, bijvoorbeeld:

- **EnergyZero** (Nederland): prijzen incl. of excl. belastingen.
- **Nord Pool** (Nederland, België en meer): day-ahead prijzen per gebied.

Voeg er een toe via Instellingen → Apparaten & diensten → *Integratie toevoegen*. Kies daarna in het Energie-dashboard per sensor **Gebruik een entiteit met de huidige prijs** en selecteer de prijssensor. Home Assistant rekent dan de echte kosten per uur uit.

> Day-ahead prijzen zijn meestal zonder energiebelasting, btw en de opslag van je leverancier. Controleer de instellingen van de integratie, of gebruik een template-sensor die ze erbij optelt.

### Kosten per uur, live

Laat zien wat je op dit moment betaalt (of verdient):

```yaml
template:
  - sensor:
      - name: "Stroomkosten nu"
        unique_id: p1meter_cost_now
        unit_of_measurement: "€/h"
        state: >
          {% set use = states('sensor.p1_meter_actual_power_consumption') | float(0) %}
          {% set ret = states('sensor.p1_meter_actual_return_delivery') | float(0) %}
          {% set price = states('sensor.energyzero_today_energy_current_hour_price') | float(0) %}
          {{ ((use - ret) * price) | round(3) }}
```

Vervang de prijssensor door die van jou. Vermogen is in kW en de prijs in €/kWh, dus de uitkomst is €/uur.

---

## 4. Slim laden met evcc

[evcc](https://evcc.io) laadt je auto met zonne-overschot of in de goedkoopste uren. Het leest de P1 meter via de **HomeWizard-compatibele API**:

1. Op de P1 meter: `/settings` → zet **HomeWizard-compatibele API** aan.
2. In `evcc.yaml`:

```yaml
meters:
  - name: grid
    type: template
    template: homewizard
    usage: grid
    host: 192.168.1.50   # IP-adres van de P1 meter

site:
  title: Thuis
  meters:
    grid: grid
```

evcc ziet dan elke seconde hoeveel stroom er naar of van het net gaat, en past de laadstroom aan.

> evcc draait ook als Home Assistant add-on.

---

## 5. Automations

### Overbelasting: laadpaal pauzeren

Stel eerst **Max. stroom per fase** in op `/settings` → *Waarschuwingen* (bijvoorbeeld 25 A). De binary sensor **Overload** verschijnt.

```yaml
automation:
  - alias: "P1 meter: laadpaal pauzeren bij overbelasting"
    trigger:
      - platform: state
        entity_id: binary_sensor.p1_meter_overload
        to: "on"
    action:
      - service: switch.turn_off
        target:
          entity_id: switch.laadpaal
      - service: notify.mobile_app_mijn_telefoon
        data:
          title: "Overbelasting"
          message: "Een fase zit boven de grens. De laadpaal is gepauzeerd."
```

### Zonne-overschot: boiler aan

```yaml
automation:
  - alias: "Zonne-overschot: boiler aan"
    trigger:
      - platform: numeric_state
        entity_id: sensor.p1_meter_actual_return_delivery
        above: 1.5          # kW
        for: "00:05:00"
    action:
      - service: switch.turn_on
        target:
          entity_id: switch.boiler
  - alias: "Geen overschot meer: boiler uit"
    trigger:
      - platform: numeric_state
        entity_id: sensor.p1_meter_actual_consumption
        above: 0.5          # kW van het net
        for: "00:05:00"
    action:
      - service: switch.turn_off
        target:
          entity_id: switch.boiler
```

### Melding als de P1 meter offline is

```yaml
automation:
  - alias: "P1 meter offline"
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_actual_power_consumption
        to: "unavailable"
        for: "00:05:00"
    action:
      - service: notify.mobile_app_mijn_telefoon
        data:
          message: "De P1 meter is al 5 minuten offline."
```

### Melding bij een stroomstoring

De meter telt stroomonderbrekingen. Gaat de teller omhoog nadat de stroom terug is, dan krijg je een bericht:

```yaml
automation:
  - alias: "Stroomstoring gedetecteerd"
    trigger:
      - platform: state
        entity_id:
          - sensor.p1_meter_short_power_outages
          - sensor.p1_meter_long_power_outages
    condition:
      - condition: template
        value_template: >
          {{ trigger.from_state.state not in ['unknown', 'unavailable']
             and trigger.to_state.state | int(0) > trigger.from_state.state | int(0) }}
    action:
      - service: notify.mobile_app_mijn_telefoon
        data:
          message: "Stroomstoring gedetecteerd ({{ trigger.to_state.name }}: {{ trigger.to_state.state }})."
```

### Wanneer was de laatste lange storing?

De sensor **Last Power Failure** toont het eindtijdstip; de attributen bevatten de duur en de laatste 10 storingen. Een melding met de duur:

```yaml
automation:
  - alias: "Lange stroomstoring gelogd"
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_last_power_failure
    condition:
      - condition: template
        value_template: "{{ trigger.from_state.state not in ['unknown', 'unavailable'] }}"
    action:
      - service: notify.mobile_app_mijn_telefoon
        data:
          message: >
            Stroomstoring van {{ (state_attr('sensor.p1_meter_last_power_failure', 'last_duration_s') / 60) | round(1) }} minuten,
            voorbij om {{ as_datetime(trigger.to_state.state).strftime('%d-%m %H:%M') }}.
```

### Meer

- **Melding bij nieuwe firmware** en **herstarten vanuit Home Assistant**: zie de [README](../README.nl.md#update-melding-in-home-assistant).
- **Herstarten uit veilige modus**: zie de [Engelse README](../README.md#automation-examples).

---

## 6. Dashboard-kaarten

Een eenvoudige overzichtskaart:

```yaml
type: entities
title: Energie nu
entities:
  - entity: sensor.p1_meter_actual_power_consumption
    name: Verbruik
  - entity: sensor.p1_meter_actual_return_delivery
    name: Teruglevering
  - entity: sensor.p1_meter_l1_instant_power_current
    name: L1
  - entity: sensor.p1_meter_l2_instant_power_current
    name: L2
  - entity: sensor.p1_meter_l3_instant_power_current
    name: L3
  - entity: binary_sensor.p1_meter_overload
    name: Overbelasting
```

Een meter (gauge) voor het huidige vermogen:

```yaml
type: gauge
entity: sensor.p1_meter_actual_power_consumption
name: Verbruik
min: 0
max: 10
severity:
  green: 0
  yellow: 3
  red: 6
```

Je kunt ook de eigen webinterface van de P1 meter als pagina toevoegen: Instellingen → Dashboards → *Dashboard toevoegen* → **Webpagina**, URL `http://p1meter.local/`.

---

## 7. Problemen oplossen

| Probleem | Oplossing |
|---|---|
| Geen apparaat in Home Assistant | Controleer `/info` → MQTT *verbonden* en *HA discovery: aan*. Kijk in de MQTT integratie (*Configureren → Luisteren naar een topic*: `homeassistant/#`) of er berichten binnenkomen |
| Sensors zijn *niet beschikbaar* | De P1 meter is offline of start opnieuw op. Controleer `/info` → *Reden laatste start* |
| Dubbele sensors | Je gebruikt twee koppelingen tegelijk (bijvoorbeeld MQTT en DSMR). Haal er één weg |
| Energie-dashboard accepteert een sensor niet | Gebruik de tarief-sensors (kWh), niet *Actual Power Consumption* (kW) |
| Waarden springen naar 0 | Stuur een ruw telegram van `/info` mee in een [issue](https://github.com/wpbezemer/esp8266_p1meter/issues/new/choose) |

Vragen? Open een [issue](https://github.com/wpbezemer/esp8266_p1meter/issues/new/choose). Nederlands is prima.
