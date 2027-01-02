# P1 meter PCB v2 (D1 mini / LOLIN C3 mini)

Eenvoudig draagbord voor een **Wemos D1 mini** (ESP8266) of **LOLIN C3 mini** (ESP32-C3). Gevoed **uit de P1 poort van de meter**, of via een **eigen USB-C aansluiting** als de meter geen (genoeg) voeding levert. Beide tegelijk mag.

![PCB v2, bovenaanzicht (schets)](pcb-v2-top.png)

*Schets van de indeling, geen echte layout. De echte layout maak je in EasyEDA (zie onderaan).*

## Wat is er nieuw ten opzichte van v1

| | v1 | v2 |
|---|---|---|
| Externe voeding | via de USB poort van de D1 mini zelf | **eigen USB-C aansluiting op het bord** |
| Plek van de USB aansluiting | hangt af van het bordje (micro-USB of USB-C) | **vast, aan de rand naast de RJ12**: makkelijk voor een behuizing |
| Terugvoeding | D1 beschermt de meter | D1 en D2: meter en USB-C-lader beschermen elkaar |
| Lader | — | werkt met elke USB-C lader (ook "slimme" laders), dankzij R2/R3 |

## Schema

```
 USB-C (alleen voeding)
  VBUS ─────────►|──────┐
                D2      │
                SS14    │
  CC1  ──[R2 5k1]── GND │
  CC2  ──[R3 5k1]── GND │
  GND  ───────────── GND│
                        │
 RJ12 (P1 poort)        │                              D1 mini / C3 mini
                        │
 pin 1  +5V  ───►|──────┼──────┬──────┬───────────────►  5V
               D1       │      │      │
               SS14    C1     C2      │
                      470µF  100nF    │
                        │      │      │
 pin 2  RTS  ───────────┼──────┼──────┘   (RTS aan het 5V net)
                        │      │
 pin 3  GND  ───────────┴──────┴──────────────────────►  G
 pin 6  GND  ─────────────────────────────────────────►  G

 pin 5  DATA ─────────────────────────┬───────────────►  RX
                                     R1 10kΩ
                                      └───────────────►  3V3
 pin 4  n.c.
```

| Net | Verbinding |
|---|---|
| `P1_5V` | RJ12 pin 1 → anode D1 |
| `USB_5V` | USB-C VBUS (alle VBUS pinnen) → anode D2 |
| `5V` | kathode D1, kathode D2, C1+, C2, RJ12 pin 2 (RTS), module **5V** |
| `GND` | RJ12 pin 3 en 6, USB-C GND (alle pinnen + behuizing), R2, R3, C1−, C2, module **G** |
| `CC1` / `CC2` | USB-C CC1 → R2 → GND, CC2 → R3 → GND |
| `DATA` | RJ12 pin 5, R1, module **RX** |
| `3V3` | R1, module **3V3** |

## Onderdelen (BOM)

| Ref | Onderdeel | Waarde / type | Zoekterm in EasyEDA / LCSC |
|---|---|---|---|
| U1 | Wemos D1 mini **of** LOLIN C3 mini | D1 mini **v3/v4 met 4 MB flash** (niet de *Lite*) | Footprint "WEMOS D1 mini" (2× 1×8, 2,54 mm) |
| J1 | RJ12 jack | 6P6C, THT, haaks | `RJ12 6P6C` |
| J2 | USB-C receptacle, **alleen voeding** | 6-pins (GND, VBUS, CC1, CC2, VBUS, GND), THT of SMD | `USB Type-C 6P` |
| D1, D2 | Schottky diode | SS14 (SMA), 1 A / 40 V | `SS14` |
| C1 | Elco | 470 µF / 10 V (of 16 V), low-ESR, Ø 8 mm | `470uF 16V` |
| C2 | Keramisch | 100 nF, 0805 | `100nF 0805` |
| R1 | Weerstand | 10 kΩ, 0805 | `10k 0805` |
| R2, R3 | Weerstand | **5,1 kΩ**, 0805 | `5.1k 0805` |
| — | 2× vrouwelijke header | 1×8, 2,54 mm | Module insteekbaar, dus vervangbaar |

Totaal ongeveer 9 onderdelen naast de module. Allemaal makkelijk met de hand te solderen (0805 en SMA); JLCPCB kan ze ook plaatsen.

## Waarom zo

- **Voeding uit de meter.** DSMR 5 levert 5 V, max. 250 mA. De ESP8266 gebruikt gemiddeld ~70–80 mA, de ESP32-C3 ~80–100 mA, met korte zendpieken van 300–400 mA. C1 levert die pieken, zodat de meter ze niet hoeft te leveren. Zonder buffer zakt de spanning in, en krijg je resets die op crashes lijken.
- **USB-C als reserve.** DSMR 4 (en oudere) meters leveren geen of te weinig voeding, en sommige meters zetten de voeding uit. Steek dan een USB-C lader in J2.
- **Twee diodes (diode-OR).** D1 en D2 zorgen dat de hoogste bron levert en dat er nooit stroom van de lader de meter in gaat, of andersom. Beide tegelijk aansluiten is dus veilig. Na de diode blijft ~4,6 V over; de 3,3 V regelaar van de module heeft daar ruim genoeg aan.
- **R2 en R3 (5,1 kΩ op CC1 en CC2).** Een USB-C lader geeft pas 5 V als hij deze weerstanden ziet. Zonder R2/R3 werkt het alleen met oude USB-A→C kabels, niet met een echte USB-C lader.
- **RTS.** De meter stuurt alleen data als RTS hoog is (DSMR: 4–5,5 V). RTS hangt aan het 5V net, dus het werkt met voeding uit de meter én uit USB-C.
- **Datalijn.** Open collector; de firmware inverteert het signaal zelf, dus geen transistor nodig. Alleen de pull-up R1. R1 mag onder de module liggen.
- **Spanningsregelaar.** Die van de module zelf. Geen extra regelaar nodig.
- **Module op headers.** Zo kun je een D1 mini vervangen door een C3 mini, of de module eruit halen om via USB te flashen.

## Layout-tips (EasyEDA)

- **Bordmaat:** ca. 62 × 44 mm, 2 lagen, 1,6 mm. Drie of vier M3-gaten in de hoeken.
- **Connectoren aan één kant:** RJ12 en USB-C aan dezelfde korte zijde. Dan gaan beide kabels dezelfde kant op en is een behuizing simpel.
- **Antenne vrij:** het uiteinde van de module met de antenne (tegenover de USB van de module) buiten het bord laten steken, of daar **geen koper** (ook geen GND-vlak) en geen onderdelen.
- **GND-vlak:** onderkant volledig GND, behalve onder de antenne. Verbind USB-C GND, RJ12 pin 3 en 6 direct met het vlak.
- **5V sporen:** minstens 0,8 mm breed (beter 1 mm). C1 dicht bij de 5V pin van de module, C2 direct ernaast.
- **DATA:** gewoon signaalspoor (0,3 mm), weg van de antenne.
- **Silkscreen:** "tedzor · P1 meter v2", de GitHub-link, "USB-C 5V" en "P1" bij de aansluitingen, en "+" bij C1.

### Stappen in EasyEDA

1. Nieuw project → **Schematic**: plaats de onderdelen uit de BOM (zoek in de bibliotheek met de zoektermen hierboven) en verbind ze zoals in het schema.
2. Gebruik voor de module de footprint **WEMOS D1 mini** (of twee losse 1×8 headers op 22,86 mm afstand).
3. **Design → Update PCB**, zet de onderdelen zoals in de schets, trek eerst de 5V en GND sporen, dan DATA.
4. **Design Rule Check**, daarna **Fabrication → Gerber** en bestellen bij JLCPCB (5 stuks kosten een paar euro).

## ESP32-C3 (LOLIN C3 mini)

De LOLIN C3 mini heeft hetzelfde formaat als de D1 mini, met 5V, GND en 3V3 op dezelfde plek. De P1 data gaat naar de plek van **RX**; op de C3 mini is dat GPIO20 (`P1_RX_PIN` in de firmware). **Controleer dit met de pinout van je bordje voordat je de PCB bestelt.** Zodra de C3 bordjes binnen zijn, testen we dit en passen we dit document aan.

## Let op

- **Kabel.** Gebruik een **rechte** RJ12 kabel (pin 1 ↔ pin 1). Gekruiste telefoonkabels werken niet.
- **Na flashen via USB eerst stroomloos** (ESP8266). Haal na een USB-flash één keer alle voeding los. Anders blijft de eerste herstart op afstand hangen.
- **Flashen via USB.** De datalijn deelt de RX pin met de USB-chip van de module. Haal tijdens het flashen de P1 kabel los, of neem de module van het bord. Daarna kan alles via `/update`.
- **C1 en de meter.** Een enkele meter schakelt de P1 voeding kort uit bij een grote inschakelstroom. Gebeurt dat, gebruik dan 220 µF.
- **Niet getest.** Dit ontwerp is nog niet als echte PCB gemaakt. Bestel eerst een kleine serie en controleer de voeding (multimeter op 5V en 3V3) voordat je de module erop zet.
