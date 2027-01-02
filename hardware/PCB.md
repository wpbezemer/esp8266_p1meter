# P1 meter PCB v2 (D1 mini / LOLIN C3 mini)

Eenvoudig draagbord voor een **Wemos D1 mini** (ESP8266) of **LOLIN C3 mini** (ESP32-C3). Gevoed **uit de P1 poort van de meter**, of via een **eigen USB-C aansluiting** als de meter geen (genoeg) voeding levert. Beide tegelijk mag.

| Bovenkant | Onderkant |
|---|---|
| ![PCB v2 bovenkant](pcb-v2-top.png) | ![PCB v2 onderkant](pcb-v2-bottom.png) |

Bord **52 × 50 mm**, 2 lagen, 4× M3. De antenne van de module steekt ~6 mm over de rechterrand (geen koper onder de antenne).

> **Status: ontworpen, nog niet gemaakt.** De ontwerpregelcontrole (DRC) geeft 0 fouten en alle nets zijn verbonden, maar het bord is nog niet besteld en getest. Bestel eerst een kleine serie en meet de voeding voordat je de module erop zet (zie [Eerste keer testen](#eerste-keer-testen)).

## Bestanden

| Bestand | Waarvoor |
|---|---|
| [`gerbers/p1meter-v2-gerbers.zip`](gerbers/p1meter-v2-gerbers.zip) | **Direct bestellen** bij JLCPCB, PCBWay, Aisler enz. |
| [`kicad/p1meter-v2.kicad_pcb`](kicad/p1meter-v2.kicad_pcb) | Het ontwerp, om te openen in **EasyEDA Pro** of KiCad (7 of nieuwer) |
| [`kicad/P1meter.pretty`](kicad/P1meter.pretty) | Footprints van de JLCPCB/LCSC-onderdelen (zitten ook al in het bord) |
| [`p1meter-v2-bom.csv`](p1meter-v2-bom.csv) | Onderdelenlijst met LCSC-nummers (BOM voor JLCPCB-montage) |
| [`p1meter-v2-cpl.csv`](p1meter-v2-cpl.csv) | Posities en rotaties van **alle** onderdelen (CPL voor JLCPCB-montage) |
| [`kicad/generate_pcb.py`](kicad/generate_pcb.py) | Script dat het bord maakt (KiCad 7 Python); voor wie iets wil aanpassen |

## Bestellen (zonder EasyEDA)

1. Ga naar [jlcpcb.com](https://jlcpcb.com) → **Order now** → **Add gerber file** → kies `p1meter-v2-gerbers.zip`.
2. De afmetingen (52 × 50 mm) en 2 lagen worden automatisch herkend. Laat de rest op standaard staan (1,6 mm, HASL). Kleur naar keuze.
3. 5 stuks kosten een paar euro plus verzending.

## Volledig laten monteren bij JLCPCB

Alle onderdelen op het bord zijn JLCPCB-onderdelen met hun eigen footprint, dus JLCPCB kan het bord **helemaal** monteren. Jij steekt daarna alleen de module in de headers.

1. Upload `p1meter-v2-gerbers.zip` (zie hierboven) en zet onderaan **PCB Assembly** aan.
2. Kies **Standard** PCBA (niet *Economic*): de RJ12, USB-C-behuizingspinnen, elco en headers zijn doorsteekonderdelen (THT). Kant: **Top**. Aantal: 2 of 5.
3. **Next** → upload `p1meter-v2-bom.csv` als BOM en `p1meter-v2-cpl.csv` als CPL.
4. JLCPCB koppelt elk onderdeel via het LCSC-nummer. Controleer of alle 8 regels een **vinkje** hebben en op voorraad zijn. Is er één uitverkocht, kies dan een gelijk onderdeel met **dezelfde footprint**.
5. Kijk in de **preview** of alles goed staat. Let vooral op:
   - **D1 en D2**: de streep (kathode) moet aan de kant van de `+5V` staan, zoals op de opdruk.
   - **C1**: de `+` van de elco bij de `+` op de opdruk.
   - **J1 (RJ12)** en **J2 (USB-C)**: de opening naar de linkerrand.
   Staat er een verkeerd, draai hem dan in de preview in stappen van 90°.
6. Bestel. De **module** (D1 mini of C3 mini) zit er niet bij: die koop je los en steek je in J3 en J4.

| Ref | Onderdeel | LCSC | Soort bij JLCPCB |
|---|---|---|---|
| J1 | RJ12 6P6C haaks, 5301-6P6C | [C3097716](https://jlcpcb.com/partdetail/C3097716) | Extended, THT |
| J2 | USB-C 6P (alleen voeding) | [C456012](https://jlcpcb.com/partdetail/C456012) | Extended, SMD |
| J3, J4 | Vrouwelijke header 1×8, 2,54 mm, 8,5 mm hoog | [C27438](https://jlcpcb.com/partdetail/C27438) | Extended, THT |
| C1 | Elco 470 µF 16 V, Ø 8 × 12 mm, 3,5 mm steek | [C2943989](https://jlcpcb.com/partdetail/C2943989) | Extended, THT |
| C2 | 100 nF 0805 | [C49678](https://jlcpcb.com/partdetail/C49678) | Basic |
| D1, D2 | SS14 Schottky (SMA) | [C2480](https://jlcpcb.com/partdetail/C2480) | Basic |
| R1 | 10 kΩ 0805 | [C17414](https://jlcpcb.com/partdetail/C17414) | Basic |
| R2, R3 | 5,1 kΩ 0805 | [C27834](https://jlcpcb.com/partdetail/C27834) | Basic |

Voorraad gecontroleerd op 2 januari 2027: alle onderdelen ruim op voorraad. *Extended*-onderdelen kosten bij JLCPCB een kleine eenmalige toeslag per soort (4 soorten).

## Openen in EasyEDA

**EasyEDA Pro** (gratis, ook in de browser op [pro.easyeda.com](https://pro.easyeda.com)):

1. **Bestand → Importeren → KiCad**.
2. Kies `p1meter-v2.kicad_pcb` (of zip de hele map `kicad/` en kies de zip).
3. Je krijgt de PCB met alle footprints, sporen, nets en het GND-vlak. Na het importeren: **vlakken opnieuw vullen** (*Rebuild copper area*) en een **DRC** draaien.
4. Van daaruit kun je ook direct bij JLCPCB bestellen.

EasyEDA *Standard* (de oude versie) leest geen KiCad 7 bestanden. Gebruik daar de Gerbers om te bestellen, of EasyEDA Pro om te wijzigen.

Er is geen apart schema-bestand. Het schema staat hieronder; alle verbindingen (nets) zitten in de PCB.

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

| Net | Verbonden pads (uit de PCB) |
|---|---|
| `P1_5V` | J1.1 (RJ12 pin 1), D1 anode |
| `VBUS` | J2 A9 + B9, D2 anode |
| `+5V` | D1 en D2 kathode, C1+, C2, J1.2 (RTS), module **5V** |
| `GND` | J1.3, J1.6, J2 A12 + B12 + behuizing, R2, R3, C1−, C2, module **G** |
| `CC1` / `CC2` | J2 A5 → R2, J2 B5 → R3 |
| `DATA` | J1.5 (RJ12 pin 5), R1, module **RX** |
| `+3V3` | R1, module **3V3** |

## Onderdelen (BOM)

| Ref | Onderdeel | Waarde / type | LCSC |
|---|---|---|---|
| — | Wemos D1 mini **of** LOLIN C3 mini | D1 mini **v3/v4 met 4 MB flash** (niet de *Lite*) | los kopen |
| J3, J4 | 2× vrouwelijke header | 1×8, 2,54 mm, **8,5 mm hoog** | C27438 |
| J1 | RJ12 jack | 6P6C, haaks, THT (5301-6P6C) | C3097716 |
| J2 | USB-C, **alleen voeding** | 6-pins SMD, TYPE-C 6P | C456012 |
| D1, D2 | Schottky diode | SS14 (SMA) | C2480 |
| C1 | Elco | 470 µF / 16 V, Ø 8 mm, 3,5 mm steek, 12 mm hoog | C2943989 |
| C2 | Keramisch | 100 nF, 0805 | C49678 |
| R1 | Weerstand | 10 kΩ, 0805 | C17414 |
| R2, R3 | Weerstand | **5,1 kΩ**, 0805 | C27834 |

Alles is ook goed met de hand te solderen. De footprints zijn precies die van deze LCSC-onderdelen; een ander merk RJ12 of USB-C past meestal **niet**.

## Indeling

- **Links** de aansluitingen: USB-C boven, RJ12 onder. Beide kabels gaan dezelfde kant op, handig voor een behuizing.
- **Rechts** de module op twee vrouwelijke headers. De **antenne wijst naar rechts** en steekt over de rand; de USB van de module wijst naar links. Dit staat ook op de opdruk (`USB ←`, `ANTENNE →`, en `5V`, `G`, `RX`, `3V3`, `RST` bij de pinnen).
- **Onder de module** liggen alleen platte SMD-onderdelen (R1 en sporen). Gebruik daarom **headers**; soldeer de module niet plat op het bord.
- **Onderkant:** volledig GND-vlak, plus één kort VBUS-spoor en tekst (versie, link, tips).

## Waarom zo

- **Voeding uit de meter.** DSMR 5 levert 5 V, max. 250 mA. De ESP8266 gebruikt gemiddeld ~70–80 mA, de ESP32-C3 ~80–100 mA, met korte zendpieken van 300–400 mA. C1 levert die pieken, zodat de meter ze niet hoeft te leveren. Zonder buffer zakt de spanning in, en krijg je resets die op crashes lijken.
- **USB-C als reserve.** DSMR 4 (en oudere) meters leveren geen of te weinig voeding, en sommige meters zetten de voeding uit. Steek dan een USB-C lader in J2.
- **Twee diodes (diode-OR).** D1 en D2 zorgen dat de hoogste bron levert en dat er nooit stroom van de lader de meter in gaat, of andersom. Beide tegelijk aansluiten is dus veilig. Na de diode blijft ~4,6 V over; de 3,3 V regelaar van de module heeft daar ruim genoeg aan.
- **R2 en R3 (5,1 kΩ op CC1 en CC2).** Een USB-C lader geeft pas 5 V als hij deze weerstanden ziet. Zonder R2/R3 werkt het alleen met oude USB-A→C kabels.
- **RTS.** De meter stuurt alleen data als RTS hoog is (DSMR: 4–5,5 V). RTS hangt aan het 5V net, dus het werkt met voeding uit de meter én uit USB-C.
- **Datalijn.** Open collector; de firmware inverteert het signaal zelf, dus geen transistor nodig. Alleen de pull-up R1.
- **Module op headers.** Zo kun je een D1 mini vervangen door een C3 mini, of de module eruit halen om via USB te flashen.

## ESP32-C3 (LOLIN C3 mini)

De LOLIN C3 mini heeft hetzelfde formaat als de D1 mini, met 5V, GND en 3V3 op dezelfde plek. De P1 data gaat naar de plek van **RX**; op de C3 mini is dat GPIO20 (`P1_RX_PIN` in de firmware). **Controleer dit met de pinout van je bordje voordat je de PCB bestelt.** Zodra de C3 bordjes binnen zijn, testen we dit en passen we dit document aan.

## Actieve P1-splitter

Het bord werkt ook op een uitgang van een **actieve (gevoede) P1-splitter** in plaats van direct op de meter:

| | Met een actieve splitter |
|---|---|
| **Voeding** | De splitter levert 5 V op pin 1, vaak meer dan de 250 mA van de meter. Het bord gebruikt die via D1, net als bij de meter. |
| **USB-C** | Niet nodig, maar mag er tegelijk in: de diodes houden de voedingen gescheiden. |
| **RTS** | Het bord zet RTS hoog. Een splitter vraagt de data meestal zelf op en negeert RTS; dat kan geen kwaad. |
| **Data** | De splitter stuurt het telegram door. De firmware merkt geen verschil. |

**Let op de datalijn.** Een P1-uitgang hoort volgens de DSMR-norm **open collector** te zijn, en goede splitters doen dat. Sommige goedkope splitters sturen de datalijn zelf naar **5 V**. Dat is te veel voor de RX-pin, zeker bij de ESP32-C3. Controleer dit met stap 4 van [Eerste keer testen](#eerste-keer-testen). Staat in de beschrijving "open collector" of "DSMR-conform", dan zit je goed.

## Eerste keer testen

1. Soldeer alles **behalve de module** (de headers wel).
2. Sluit alleen USB-C aan. Meet met een multimeter tussen **G** en **5V** op de header: ~4,6–4,8 V.
3. Haal USB-C los en sluit de meter (of de splitter) aan met een rechte RJ12 kabel. Meet weer: ~4,6–4,8 V (alleen bij DSMR 5 of een actieve splitter).
4. Meet met de meter of splitter aangesloten tussen **G** en **RX**: zonder module hoort daar **nooit meer dan ~0,5 V** te staan, want de pull-up krijgt pas 3,3 V van de module. Zie je rond **5 V**? Dan stuurt de meter of splitter de datalijn actief; sluit de module dan **niet** aan.
5. Meet tussen **5V** en **3V3**: geen kortsluiting.
6. Alles goed? Stroom eraf, module erop (antenne naar rechts, USB naar links), en aansluiten.

## Let op

- **Kabel.** Gebruik een **rechte** RJ12 kabel (pin 1 ↔ pin 1). Gekruiste telefoonkabels werken niet.
- **Richting van de module.** Antenne naar rechts (over de rand), USB naar links. Verkeerd om insteken zet 5 V op de verkeerde pinnen.
- **Na flashen via USB eerst stroomloos** (ESP8266). Haal na een USB-flash één keer alle voeding los. Anders blijft de eerste herstart op afstand hangen.
- **Flashen via USB.** De datalijn deelt de RX pin met de USB-chip van de module. Haal tijdens het flashen de P1 kabel los, of neem de module van het bord. Daarna kan alles via `/update`.
- **C1 en de meter.** Een enkele meter schakelt de P1 voeding kort uit bij een grote inschakelstroom. Gebeurt dat, gebruik dan 220 µF.
