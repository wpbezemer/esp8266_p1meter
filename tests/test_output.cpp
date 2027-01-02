// Tests voor het JSON topic en de HomeWizard-compatibele API (/api/v1/data).
#include "stubs.h"
#include <cstdarg>
#include <vector>

// Print en F() zoals op de ESP: F() levert een apart pointertype op
class __FlashStringHelper;
#undef F
#define F(x) (reinterpret_cast<const __FlashStringHelper *>(x))
struct Print {
    std::string s;
    virtual ~Print() {}
    virtual size_t write(uint8_t c) { s += (char)c; return 1; }
    size_t print(const char *t) { size_t n = 0; while (*t) n += write((uint8_t)*t++); return n; }
    size_t print(const __FlashStringHelper *t) { return print(reinterpret_cast<const char *>(t)); }
    size_t print(char c) { return write((uint8_t)c); }
    size_t print(long v) { return print(std::to_string(v).c_str()); }
    size_t print(int v) { return print((long)v); }
    size_t printf_P(const char *fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof(b), fmt, a); va_end(a); return print(b); }
};
#define snprintf_P snprintf

//@@GENERATED@@

// Waarde van een sleutel uit een plat JSON object (genoeg voor deze test)
static std::string val(const std::string &j, const char *key) {
    std::string k = std::string("\"") + key + "\":";
    size_t i = j.find(k);
    if (i == std::string::npos) return "<geen>";
    i += k.size();
    size_t e = i;
    if (j[i] == '"') { e = j.find('"', i + 1) + 1; }
    else while (e < j.size() && j[e] != ',' && j[e] != '}') e++;
    return j.substr(i, e - i);
}
static bool validJson(const std::string &j) {   // haakjes kloppen en geen ",," of ",}"
    int d = 0; bool inStr = false;
    for (size_t i = 0; i < j.size(); i++) {
        char c = j[i];
        if (inStr) { if (c == '\\') i++; else if (c == '"') inStr = false; continue; }
        if (c == '"') inStr = true; else if (c == '{') d++; else if (c == '}') d--;
    }
    return d == 0 && !inStr && j.front() == '{' && j.back() == '}' &&
           j.find(",,") == std::string::npos && j.find(",}") == std::string::npos && j.find("{,") == std::string::npos;
}
#define CHECK_VAL(j, k, v) CHECK_STR(val(j, k).c_str(), v)

static void setNL3() {
    capacitySeen = false;
    strcpy(DSRMTIMESTAMP, "270102142617W"); strcpy(DSRMVERSION, "50");
    strcpy(EQUIPMENTID, "4530303737"); strcpy(GASEQUIPMENTID, "4730303538");
    ACTUAL_TARIF_GROUP = 2;
    CONSUMPTION_LOW_TARIF = 11916392; CONSUMPTION_HIGH_TARIF = 9170374;
    RETURNDELIVERY_LOW_TARIF = 4765378; RETURNDELIVERY_HIGH_TARIF = 11007639;
    ACTUAL_CONSUMPTION = 2704; ACTUAL_RETURNDELIVERY = 0;
    L1_INSTANT_POWER_USAGE = 94;   L1_INSTANT_POWER_RETURN = 0; L1_INSTANT_POWER_CURRENT = 1000;  L1_VOLTAGE = 224000;
    L2_INSTANT_POWER_USAGE = 2267; L2_INSTANT_POWER_RETURN = 0; L2_INSTANT_POWER_CURRENT = 10000; L2_VOLTAGE = 221000;
    L3_INSTANT_POWER_USAGE = 327;  L3_INSTANT_POWER_RETURN = 0; L3_INSTANT_POWER_CURRENT = 1000;  L3_VOLTAGE = 226500;
    GAS_METER_M3 = 3699537;
    SHORT_POWER_OUTAGES = 18; LONG_POWER_OUTAGES = 11; SHORT_POWER_DROPS = 0; SHORT_POWER_PEAKS = 5;
}

int main() {
    // --- printMilli ---
    { Print p; printMilli(p, 11916392); CHECK_STR(p.s.c_str(), "11916.392"); }
    { Print p; printMilli(p, 0); CHECK_STR(p.s.c_str(), "0.000"); }
    { Print p; printMilli(p, 5); CHECK_STR(p.s.c_str(), "0.005"); }
    { Print p; printMilli(p, -1500); CHECK_STR(p.s.c_str(), "-1.500"); }

    // --- JSON topic, Nederlandse 3-fase meter ---
    setNL3();
    { Print p; printJsonTopic(p); const std::string &j = p.s;
      CHECK(validJson(j));
      CHECK_VAL(j, "ts", "\"270102142617W\"");
      CHECK_VAL(j, "tariff", "2");
      CHECK_VAL(j, "power_w", "2704");
      CHECK_VAL(j, "energy_import_kwh", "21086.766");
      CHECK_VAL(j, "energy_import_t1_kwh", "11916.392");
      CHECK_VAL(j, "energy_export_t2_kwh", "11007.639");
      CHECK_VAL(j, "l2_current_a", "10.000");
      CHECK_VAL(j, "l3_voltage_v", "226.500");
      CHECK_VAL(j, "gas_m3", "3699.537");
      CHECK_VAL(j, "short_outages", "18");
      CHECK_VAL(j, "average_demand_quarter_w", "<geen>");
      CHECK(j.size() < 900);                       // past in de MQTT buffer van publishJsonTopic
    }
    // --- teruglevering: netto vermogen negatief ---
    ACTUAL_CONSUMPTION = 0; ACTUAL_RETURNDELIVERY = 1850; L1_INSTANT_POWER_USAGE = 0; L1_INSTANT_POWER_RETURN = 1850;
    { Print p; printJsonTopic(p); CHECK_VAL(p.s, "power_w", "-1850"); CHECK_VAL(p.s, "power_export_w", "1850"); }

    // --- HomeWizard /api/v1/data, 3 fasen ---
    setNL3();
    { Print p; printHwData(p, "Teddy", -44); const std::string &j = p.s;
      CHECK(validJson(j));
      CHECK_VAL(j, "wifi_ssid", "\"Teddy\"");
      CHECK_VAL(j, "wifi_strength", "100");
      CHECK_VAL(j, "smr_version", "50");
      CHECK_VAL(j, "unique_id", "\"4530303737\"");
      CHECK_VAL(j, "active_tariff", "2");
      CHECK_VAL(j, "total_power_import_kwh", "21086.766");
      CHECK_VAL(j, "total_power_import_t2_kwh", "9170.374");
      CHECK_VAL(j, "total_power_export_kwh", "15773.017");
      CHECK_VAL(j, "active_power_w", "2704");
      CHECK_VAL(j, "active_power_l2_w", "2267");
      CHECK_VAL(j, "active_voltage_l1_v", "224.000");
      CHECK_VAL(j, "active_current_l2_a", "10.000");
      CHECK_VAL(j, "voltage_swell_l1_count", "5");
      CHECK_VAL(j, "any_power_fail_count", "18");
      CHECK_VAL(j, "long_power_fail_count", "11");
      CHECK_VAL(j, "total_gas_m3", "3699.537");
      CHECK_VAL(j, "gas_unique_id", "\"4730303538\"");
      CHECK_VAL(j, "montly_power_peak_w", "<geen>");
    }
    { Print p; printHwData(p, "x", -75); CHECK_VAL(p.s, "wifi_strength", "50"); }
    { Print p; printHwData(p, "x", -120); CHECK_VAL(p.s, "wifi_strength", "0"); }
    // teruglevering per fase: negatief, zoals HomeWizard
    L1_INSTANT_POWER_USAGE = 0; L1_INSTANT_POWER_RETURN = 900;
    { Print p; printHwData(p, "x", -50); CHECK_VAL(p.s, "active_power_l1_w", "-900"); }

    // --- 1-fase meter zonder gas: L2/L3 en gas weggelaten ---
    setNL3();
    L2_INSTANT_POWER_USAGE = L2_INSTANT_POWER_RETURN = L2_INSTANT_POWER_CURRENT = L2_VOLTAGE = 0;
    L3_INSTANT_POWER_USAGE = L3_INSTANT_POWER_RETURN = L3_INSTANT_POWER_CURRENT = L3_VOLTAGE = 0;
    GAS_METER_M3 = 0; GASEQUIPMENTID[0] = '\0';
    { Print p; printHwData(p, "x", -50); const std::string &j = p.s;
      CHECK(validJson(j));
      CHECK_VAL(j, "active_power_l2_w", "<geen>");
      CHECK_VAL(j, "active_voltage_l3_v", "<geen>");
      CHECK_VAL(j, "total_gas_m3", "<geen>");
      CHECK_VAL(j, "active_power_l1_w", "94"); }
    { Print p; printJsonTopic(p); CHECK(validJson(p.s)); CHECK_VAL(p.s, "l2_voltage_v", "<geen>"); CHECK_VAL(p.s, "gas_m3", "<geen>"); }

    // --- Belgische meter: capaciteitstarief ---
    setNL3();
    capacitySeen = true; AVG_DEMAND_QUARTER = 2351; MAX_DEMAND_MONTH = 2589;
    { Print p; printHwData(p, "x", -50); CHECK(validJson(p.s));
      CHECK_VAL(p.s, "active_power_average_w", "2351"); CHECK_VAL(p.s, "montly_power_peak_w", "2589"); }
    { Print p; printJsonTopic(p); CHECK(validJson(p.s));
      CHECK_VAL(p.s, "average_demand_quarter_w", "2351"); CHECK_VAL(p.s, "max_demand_month_w", "2589"); CHECK(p.s.size() < 900); }

    // --- escaping in tekstvelden ---
    setNL3();
    { Print p; printHwData(p, "Mijn \"wifi\"", -50); CHECK(validJson(p.s)); CHECK_VAL(p.s, "wifi_ssid", "\"Mijn \\\""); }

    return finish("test_output");
}
