// Tests voor de P1 uitlezing: NL en BE telegrammen, CRC, lange regels, DSMR doorsturen.
// De firmware-functies worden door run_tests.py ingevoegd (zie GENERATED hieronder).
#include "stubs.h"

// --- nabootsing van de seriële poort ---
static std::string g_input; static size_t g_pos = 0;
struct FakeSerial {
    bool available() { return g_pos < g_input.size(); }
    int readBytesUntil(char t, char *b, int n) {
        int c = 0;
        while (c < n && g_pos < g_input.size()) { char ch = g_input[g_pos++]; if (ch == t) return c; b[c++] = ch; }
        return c;
    }
} P1Serial;
struct { void wdtDisable() {} void wdtEnable(int) {} } ESP;

// --- wat validateTelegram() verder aanraakt ---
struct { unsigned telegramsOk = 0, crcErrors = 0, telegramStarts = 0, telegramEnds = 0, meterSkipped = 0;
         unsigned long lastTelegramAt = 0, intervalMin = 0xFFFFFFFFUL, intervalMax = 0; } stats;
struct { bool connected() { return false; } } mqtt_client;
unsigned long LAST_UPDATE_SENT = 0, updateInterval = 1000;
#define INTERVAL_TOLERANCE 500UL
void send_data_to_broker() {}
unsigned int currentCRC = 0;
bool capacitySeen = false;
bool dsmrServerRunning = true;
static std::string g_forwarded;
void dsmrForward(const char *d, int l, bool) { g_forwarded.append(d, l); }

//@@GENERATED@@

// --- helpers ---
static unsigned crcOf(const std::string &s) { return CRC16(0, (unsigned char*)s.data(), s.size()); }
static std::string withCrc(const std::string &body) { char b[8]; snprintf(b, 8, "%04X", crcOf(body)); return body + b + "\r\n"; }
static void feed(const std::string &data) {
    g_input = data; g_pos = 0; g_forwarded.clear();
    while (P1Serial.available()) { g_millis += 1100; read_p1_hardwareserial(); }
}
static void resetAll() {
    memset(&stats, 0, sizeof(stats)); stats.intervalMin = 0xFFFFFFFFUL;
    capacitySeen = false; lineContinues = false; currentCRC = 0;
    CONSUMPTION_LOW_TARIF = CONSUMPTION_HIGH_TARIF = GAS_METER_M3 = AVG_DEMAND_QUARTER = MAX_DEMAND_MONTH = 0;
    DSRMVERSION[0] = GASEQUIPMENTID[0] = EQUIPMENTID[0] = GASMETERTYPE[0] = 0;
    memset(mbusType, 0, sizeof(mbusType)); gasChannel = 0;
}

static const std::string NL =
    "/XMX5LGBBFG1012463817\r\n\r\n1-3:0.2.8(50)\r\n0-0:1.0.0(180624024002S)\r\n"
    "0-0:96.1.1(4530303331303033323632373634333136)\r\n1-0:1.8.1(002200.945*kWh)\r\n1-0:1.8.2(001961.604*kWh)\r\n"
    "1-0:2.8.1(000000.000*kWh)\r\n1-0:2.8.2(000012.345*kWh)\r\n0-0:96.14.0(0002)\r\n1-0:1.7.0(00.378*kW)\r\n"
    "1-0:2.7.0(00.000*kW)\r\n0-0:96.7.21(00003)\r\n0-0:96.7.9(00001)\r\nLONG1-0:32.32.0(00000)\r\n1-0:32.36.0(00000)\r\n"
    "1-0:31.7.0(002*A)\r\n1-0:21.7.0(00.378*kW)\r\n1-0:22.7.0(00.000*kW)\r\n1-0:32.7.0(231.4*V)\r\n"
    "0-1:24.1.0(003)\r\n0-1:96.1.0(4730303235303033333630383535373136)\r\n0-1:24.2.1(180624020000S)(00968.481*m3)\r\n!";

static const std::string BE =
    "/FLU5\\253770234_A\r\n\r\n0-0:96.1.4(50217)\r\n0-0:96.1.1(3153414733313031303231363035)\r\n"
    "0-0:1.0.0(200512135409S)\r\n1-0:1.8.1(000000.034*kWh)\r\n1-0:1.8.2(000015.758*kWh)\r\n1-0:2.8.1(000000.000*kWh)\r\n"
    "1-0:2.8.2(000000.011*kWh)\r\n1-0:1.4.0(02.351*kW)\r\n1-0:1.6.0(200509134558S)(02.589*kW)\r\n"
    "0-0:98.1.0(3)(1-0:1.6.0)(1-0:1.6.0)(200501000000S)(200423192538S)(03.695*kW)(200401000000S)(200305122139S)(05.980*kW)(200301000000S)(200210035421W)(04.318*kW)\r\n"
    "0-0:96.14.0(0001)\r\n1-0:1.7.0(00.000*kW)\r\n1-0:2.7.0(00.000*kW)\r\n1-0:32.7.0(234.7*V)\r\n1-0:31.7.0(000.00*A)\r\n"
    "0-0:96.13.0()\r\n0-1:24.1.0(003)\r\n0-1:96.1.1(37464C4F32313139303333373333)\r\n0-1:24.2.3(200512134558S)(00112.384*m3)\r\n!";

static std::string nlWithLongLine(size_t n) {
    std::string b = NL; size_t p = b.find("LONG");
    std::string line = n ? "0-0:96.13.0(" + std::string(n - 13, '4') + ")\r\n" : "";
    return b.replace(p, 4, line);
}

int main() {
    printf("test_parse\n");

    // 1. Nederlands telegram
    resetAll();
    std::string t = withCrc(nlWithLongLine(0));
    feed(t + t);
    CHECK_EQ(stats.telegramsOk, 2);
    CHECK_EQ(stats.crcErrors, 0);
    CHECK_EQ(CONSUMPTION_LOW_TARIF, 2200945);
    CHECK_EQ(CONSUMPTION_HIGH_TARIF, 1961604);
    CHECK_EQ(RETURNDELIVERY_HIGH_TARIF, 12345);
    CHECK_EQ(ACTUAL_CONSUMPTION, 378);
    CHECK_EQ(L1_VOLTAGE, 231400);
    CHECK_EQ(L1_INSTANT_POWER_CURRENT, 2000);
    CHECK_EQ(GAS_METER_M3, 968481);
    CHECK_EQ(ACTUAL_TARIF_GROUP, 2);
    CHECK_EQ(SHORT_POWER_OUTAGES, 3);
    CHECK_EQ(LONG_POWER_OUTAGES, 1);
    CHECK_STR(DSRMVERSION, "50");
    CHECK_STR(DSRMTIMESTAMP, "180624024002S");
    CHECK_STR(GASEQUIPMENTID, "4730303235303033333630383535373136");
    CHECK(!capacitySeen);
    CHECK(g_forwarded == t + t);                      // DSMR poort: byte voor byte gelijk
    // Geschiedenis: twee telegrammen in hetzelfde uur = één keer opslaan
    CHECK_EQ(g_histSaves, 1);
    CHECK_EQ(g_histRecords, 1);                        // dag- en maandstand één keer vastgelegd
    CHECK_EQ(hist.nHours, 1);
    CHECK_EQ(hist.dayStartImp, 2200945 + 1961604);
    CHECK_EQ(hist.dayStartGas, 968481);
    CHECK_EQ(hist.dayStartMin, 2 * 60 + 40);

    // 2. Belgisch telegram (capaciteitstarief, gas op 0-1:24.2.3)
    resetAll();
    t = withCrc(BE);
    feed(t);
    CHECK_EQ(stats.telegramsOk, 1);
    CHECK_EQ(stats.crcErrors, 0);
    CHECK(capacitySeen);
    CHECK_EQ(AVG_DEMAND_QUARTER, 2351);
    CHECK_EQ(MAX_DEMAND_MONTH, 2589);
    CHECK_EQ(GAS_METER_M3, 112384);
    CHECK_EQ(CONSUMPTION_HIGH_TARIF, 15758);
    CHECK_STR(DSRMVERSION, "50217");
    CHECK_STR(GASEQUIPMENTID, "37464C4F32313139303333373333");
    CHECK(g_forwarded == t);

    // 3. Lange regels (langer dan de regelbuffer) houden de CRC geldig
    for (size_t n : {(size_t)P1_MAXLINELENGTH, (size_t)P1_MAXLINELENGTH + 1, (size_t)318, (size_t)613}) {
        resetAll();
        t = withCrc(nlWithLongLine(n));
        feed(t);
        CHECK_EQ(stats.telegramsOk, 1);
        CHECK_EQ(stats.crcErrors, 0);
        CHECK_EQ(GAS_METER_M3, 968481);
        CHECK(g_forwarded == t);
    }

    // 4. Beschadigd telegram: CRC fout geteld, volgende goede telegram wel verwerkt
    resetAll();
    t = withCrc(nlWithLongLine(0));
    std::string bad = t; bad[60] ^= 1;
    feed(bad + t);
    CHECK_EQ(stats.crcErrors, 1);
    CHECK_EQ(stats.telegramsOk, 1);
    CHECK_EQ(stats.telegramStarts, 2);
    CHECK_EQ(stats.telegramEnds, 2);

    // 5. Ruw telegram op aanvraag
    resetAll();
    rawState = RAW_WAIT;
    t = withCrc(BE);
    feed(t);
    CHECK(rawState == RAW_READY);
    CHECK(rawBuf != nullptr && std::string(rawBuf, rawLen) == t);
    rawFree();
    CHECK(rawState == RAW_IDLE && rawBuf == nullptr);

    // 6. Watermeter op kanaal 1, gasmeter op kanaal 2
    resetAll();
    {
        std::string w = NL;
        const std::string oldGas = "0-1:24.1.0(003)\r\n0-1:96.1.0(4730303235303033333630383535373136)\r\n0-1:24.2.1(180624020000S)(00968.481*m3)\r\n";
        size_t p = w.find(oldGas); CHECK(p != std::string::npos);
        w.replace(p, oldGas.size(),
            "0-1:24.1.0(007)\r\n0-1:96.1.0(5730303030303030303030303030303031)\r\n0-1:24.2.1(180624020000S)(00123.456*m3)\r\n"
            "0-2:24.1.0(003)\r\n0-2:96.1.0(4730303030303030303030303030303032)\r\n0-2:24.2.1(180624020000S)(01234.567*m3)\r\n");
        w.replace(w.find("LONG"), 4, "");
        t = withCrc(w);
        feed(t + t);
        CHECK_EQ(stats.telegramsOk, 2);
        CHECK_EQ(GAS_METER_M3, 1234567);
        CHECK_STR(GASEQUIPMENTID, "4730303030303030303030303030303032");
        CHECK_STR(GASMETERTYPE, "003");
        CHECK_EQ(gasChannel, 2);
    }

    // 7. Gas op kanaal 3 zonder andere apparaten, Belgisch formaat (24.2.3, 96.1.1)
    resetAll();
    t = withCrc("/FLU5\\253770234_A\r\n\r\n0-0:96.1.4(50217)\r\n0-0:1.0.0(200512135409S)\r\n1-0:1.8.1(000001.000*kWh)\r\n"
                "0-3:24.1.0(003)\r\n0-3:96.1.1(37464C4F32313139303333373333)\r\n0-3:24.2.3(200512134558S)(00777.001*m3)\r\n!");
    feed(t);
    CHECK_EQ(stats.telegramsOk, 1);
    CHECK_EQ(GAS_METER_M3, 777001);
    CHECK_STR(GASEQUIPMENTID, "37464C4F32313139303333373333");
    CHECK_EQ(gasChannel, 3);

    // 8. Alleen een watermeter: geen gas
    resetAll();
    t = withCrc("/XMX5LGBBFG1012463817\r\n\r\n1-3:0.2.8(50)\r\n0-0:1.0.0(180624024002S)\r\n1-0:1.8.1(002200.945*kWh)\r\n"
                "0-1:24.1.0(007)\r\n0-1:96.1.0(5730303030303030303030303030303031)\r\n0-1:24.2.1(180624020000S)(00123.456*m3)\r\n!");
    feed(t);
    CHECK_EQ(stats.telegramsOk, 1);
    CHECK_EQ(GAS_METER_M3, 0);
    CHECK_STR(GASEQUIPMENTID, "");
    CHECK_EQ(gasChannel, 0);

    // 9. Oude meter zonder typeregel: gas op kanaal 1 zoals voorheen
    resetAll();
    t = withCrc("/ISk5\\2MT382-1000\r\n\r\n1-3:0.2.8(40)\r\n0-0:1.0.0(180624024002S)\r\n1-0:1.8.1(002200.945*kWh)\r\n"
                "0-1:24.2.1(180624020000S)(00555.500*m3)\r\n!");
    feed(t);
    CHECK_EQ(GAS_METER_M3, 555500);

    // Storingslogboek: lange regel (> 128 tekens) komt in stukken binnen, CRC blijft kloppen
    {
        resetAll();
        std::string b = NL; size_t p = b.find("LONG");
        b.replace(p, 4, "1-0:99.97.0(5)(0-0:96.7.19)(180101101010W)(0000000100*s)(180202101010W)(0000000200*s)"
                        "(180303101010W)(0000000300*s)(180404101010S)(0000000400*s)(180505101010S)(0000000500*s)\r\n");
        feed(withCrc(b));
        CHECK_EQ(stats.telegramsOk, 1);
        CHECK_EQ(stats.crcErrors, 0);
        CHECK(powerLogSeen);
        CHECK_EQ(powerLogCount, 5);
        CHECK_STR(powerLog[4].ts, "180505101010S");
        CHECK_EQ(powerLog[4].dur, 500);
        CHECK_EQ(CONSUMPTION_LOW_TARIF, 2200945);      // rest van het telegram nog steeds goed
    }

    return finish("test_parse");
}
