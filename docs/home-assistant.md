# Home Assistant guide

🇳🇱 [Nederlandse versie](home-assistant.nl.md) · [← README](../README.md)

This guide takes you from a working P1 meter to a complete energy setup in Home Assistant: the Energy dashboard, dynamic prices, smart charging with evcc, and useful automations. Everything stays local: no cloud account, no subscription.

- [1. Connect the P1 meter](#1-connect-the-p1-meter)
- [2. Energy dashboard](#2-energy-dashboard)
- [3. Dynamic energy prices](#3-dynamic-energy-prices)
- [4. Smart EV charging with evcc](#4-smart-ev-charging-with-evcc)
- [5. Automations](#5-automations)
- [6. Dashboard cards](#6-dashboard-cards)
- [7. Troubleshooting](#7-troubleshooting)

> **Entity names.** The examples use the names of a P1 meter called *P1 Meter*, for example `sensor.p1_meter_actual_power_consumption`. Newer devices are called *P1 Meter &lt;chip id&gt;*, so your entity IDs can have an extra part. Look them up under **Settings → Devices & services → MQTT → P1 Meter**.

---

## 1. Connect the P1 meter

There are three ways. Pick **one**, to avoid double sensors.

| | MQTT discovery (recommended) | DSMR integration | HomeWizard integration |
|---|---|---|---|
| Needs | an MQTT broker (Mosquitto add-on) | nothing extra | nothing extra |
| Update speed | every second | every second | every 5 seconds |
| Extras | crash/safe-mode sensors, firmware update entity, overload warning, diagnostics | standard DSMR sensors | standard HomeWizard sensors |
| Turn on | `/settings` → *Home Assistant discovery* | `/settings` → *DSMR port*, then add the integration with `socket://p1meter.local:8088` | `/settings` → *HomeWizard API*, then add the integration |

### MQTT discovery in 3 steps

1. **Install an MQTT broker**: Settings → Add-ons → *Mosquitto broker* → Install → Start. Add the **MQTT** integration when Home Assistant offers it.
2. **Create a user for the P1 meter**: Settings → People → Users → Add user (for example `p1meter`).
3. **Fill in the broker on the P1 meter**: `/settings` → *MQTT broker*: the IP address of Home Assistant, port `1883`, that user and password. Turn on *Home Assistant discovery*.

Within a minute the device **P1 Meter** appears with all sensors.

---

## 2. Energy dashboard

Settings → Dashboards → **Energy** (or Settings → Energy):

| Section | Add these sensors |
|---|---|
| **Grid consumption** | *Consumption Low Tariff* and *Consumption High Tariff* |
| **Return to grid** | *Return Delivery Low Tariff* and *Return Delivery High Tariff* |
| **Gas consumption** | *Gas Usage* |

The sensors are already in kWh and m³ with the right state class, so Home Assistant accepts them directly. The first bars appear after about an hour.

**Fixed prices:** select *Use a static price* per sensor and fill in your tariff (€/kWh, including taxes).
**Dynamic prices:** see the next chapter.

> Solar panels? Add your inverter under *Solar panels*. Home Assistant then calculates self-consumption from the inverter and the P1 meter together.

---

## 3. Dynamic energy prices

With a dynamic contract the price changes every hour (or every quarter). Home Assistant has built-in integrations that provide those prices, for example:

- **EnergyZero** (Netherlands): prices incl. or excl. taxes.
- **Nord Pool** (Netherlands, Belgium and more): day-ahead prices per area.

Add one via Settings → Devices & services → *Add integration*. Then, in the Energy dashboard, choose per sensor **Use an entity with current price** and select the price sensor. Home Assistant then calculates the real costs per hour.

> Day-ahead prices usually exclude energy tax, VAT and your supplier's margin. Check the integration's settings, or use a template sensor that adds them.

### Live cost per hour

Shows what you are paying (or earning) right now:

```yaml
template:
  - sensor:
      - name: "Electricity cost now"
        unique_id: p1meter_cost_now
        unit_of_measurement: "€/h"
        state: >
          {% set use = states('sensor.p1_meter_actual_power_consumption') | float(0) %}
          {% set ret = states('sensor.p1_meter_actual_return_delivery') | float(0) %}
          {% set price = states('sensor.energyzero_today_energy_current_hour_price') | float(0) %}
          {{ ((use - ret) * price) | round(3) }}
```

Replace the price sensor with yours. Power is in kW and the price in €/kWh, so the result is €/hour.

---

## 4. Smart EV charging with evcc

[evcc](https://evcc.io) charges your car with solar surplus or at the cheapest hours. It reads the P1 meter via the **HomeWizard-compatible API**:

1. On the P1 meter: `/settings` → turn on **HomeWizard-compatible API**.
2. In `evcc.yaml`:

```yaml
meters:
  - name: grid
    type: template
    template: homewizard
    usage: grid
    host: 192.168.1.50   # IP address of the P1 meter

site:
  title: Home
  meters:
    grid: grid
```

evcc then sees every second how much power goes to or comes from the grid, and adjusts the charging current.

> evcc also runs as a Home Assistant add-on.

---

## 5. Automations

### Overload: pause the charger

Set **Max. current per phase** on `/settings` → *Warnings* first (for example 25 A). The binary sensor **Overload** appears.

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
      - service: notify.mobile_app_my_phone
        data:
          title: "Overload"
          message: "A phase is above the limit. The charger has been paused."
```

### Solar surplus: turn on the boiler

```yaml
automation:
  - alias: "Solar surplus: boiler on"
    trigger:
      - platform: numeric_state
        entity_id: sensor.p1_meter_actual_return_delivery
        above: 1.5          # kW
        for: "00:05:00"
    action:
      - service: switch.turn_on
        target:
          entity_id: switch.boiler
  - alias: "Solar surplus gone: boiler off"
    trigger:
      - platform: numeric_state
        entity_id: sensor.p1_meter_actual_consumption
        above: 0.5          # kW from the grid
        for: "00:05:00"
    action:
      - service: switch.turn_off
        target:
          entity_id: switch.boiler
```

### Notification when the P1 meter is offline

```yaml
automation:
  - alias: "P1 meter offline"
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_actual_power_consumption
        to: "unavailable"
        for: "00:05:00"
    action:
      - service: notify.mobile_app_my_phone
        data:
          message: "The P1 meter has been offline for 5 minutes."
```

### Notification on a power outage

The meter counts power outages. When the counter goes up after the meter comes back, you get a message:

```yaml
automation:
  - alias: "Power outage detected"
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
      - service: notify.mobile_app_my_phone
        data:
          message: "Power outage detected ({{ trigger.to_state.name }}: {{ trigger.to_state.state }})."
```

### When did the last long power failure happen?

The sensor **Last Power Failure** shows the end time; the attributes hold the duration and the last 10 failures. A notification with the duration:

```yaml
automation:
  - alias: "Long power failure logged"
    trigger:
      - platform: state
        entity_id: sensor.p1_meter_last_power_failure
    condition:
      - condition: template
        value_template: "{{ trigger.from_state.state not in ['unknown', 'unavailable'] }}"
    action:
      - service: notify.mobile_app_my_phone
        data:
          message: >
            Power failure of {{ (state_attr('sensor.p1_meter_last_power_failure', 'last_duration_s') / 60) | round(1) }} minutes,
            ended {{ as_datetime(trigger.to_state.state).strftime('%d-%m %H:%M') }}.
```

### More

- **Firmware update notification** and **restart from Home Assistant**: see the [README](../README.md#home-assistant).
- **Restart out of safe mode**: see [Automation examples](../README.md#automation-examples).

---

## 6. Dashboard cards

A simple overview card:

```yaml
type: entities
title: Energy now
entities:
  - entity: sensor.p1_meter_actual_power_consumption
    name: Usage
  - entity: sensor.p1_meter_actual_return_delivery
    name: Return
  - entity: sensor.p1_meter_l1_instant_power_current
    name: L1
  - entity: sensor.p1_meter_l2_instant_power_current
    name: L2
  - entity: sensor.p1_meter_l3_instant_power_current
    name: L3
  - entity: binary_sensor.p1_meter_overload
    name: Overload
```

A gauge for the current power:

```yaml
type: gauge
entity: sensor.p1_meter_actual_power_consumption
name: Usage
min: 0
max: 10
severity:
  green: 0
  yellow: 3
  red: 6
```

The P1 meter's own web interface can also be added as a page: Settings → Dashboards → *Add dashboard* → **Webpage**, URL `http://p1meter.local/`.

---

## 7. Troubleshooting

| Problem | Solution |
|---|---|
| No device in Home Assistant | Check `/info` → MQTT *connected* and *HA discovery: on*. Check in the MQTT integration (*Configure → Listen to a topic*: `homeassistant/#`) if messages arrive |
| Sensors are *unavailable* | The P1 meter is offline or restarting. Check `/info` → *Last start reason* |
| Double sensors | You use two connection methods at once (for example MQTT and DSMR). Remove one |
| Energy dashboard does not accept a sensor | Use the tariff sensors (kWh), not *Actual Power Consumption* (kW) |
| Values jump to 0 | Send a raw telegram from `/info` in an [issue](https://github.com/wpbezemer/esp8266_p1meter/issues/new/choose) |

Questions? Open an [issue](https://github.com/wpbezemer/esp8266_p1meter/issues/new/choose). Dutch is fine too.
