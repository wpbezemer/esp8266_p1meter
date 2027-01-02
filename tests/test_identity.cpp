// Tests voor de apparaat identiteit: bestaande installatie houdt haar naam, nieuwe krijgt een unieke.
#include "stubs.h"
#define HOSTNAME "p1meter"
#define EEPROM_ADDR_DEVICE_NAME 207
#define EEPROM_ADDR_IDENTITY 239
static uint8_t g_mem[256];
struct { uint8_t read(int a) { return g_mem[a]; } void write(int a, uint8_t v) { g_mem[a] = v; } void commit() {} } EEPROM;
static uint32_t g_chip = 0x9F4AC7;
static uint32_t chipId() { return g_chip; }
static String read_eeprom(int o, int l) { std::string r; for (int i = 0; i < l; i++) { char c = g_mem[o + i]; if (!c) break; r += c; } return r; }
static void write_eeprom(int o, int l, String v) { for (int i = 0; i < l; i++) g_mem[o + i] = (size_t)i < v.size() ? v[i] : 0; }

//@@GENERATED@@

static void reset() { strcpy(deviceName, HOSTNAME); strcpy(deviceIdHA, "p1meter1337"); strcpy(uniquePrefix, "p1_"); legacyIdentity = true; }

int main() {
    printf("test_identity\n");
    // Bestaande installatie (instellingen aanwezig, geen identiteit): houdt de oude namen
    memset(g_mem, 0xFF, sizeof(g_mem)); reset(); identitySetup(true);
    CHECK(legacyIdentity); CHECK_STR(deviceName, "p1meter"); CHECK_STR(deviceIdHA, "p1meter1337"); CHECK_STR(uniquePrefix, "p1_");
    reset(); identitySetup(true);                          // herstart: blijft gelijk
    CHECK(legacyIdentity); CHECK_STR(deviceName, "p1meter");

    // Nieuwe installatie: unieke namen met de chip ID
    memset(g_mem, 0xFF, sizeof(g_mem)); reset(); identitySetup(false);
    CHECK(!legacyIdentity); CHECK_STR(deviceName, "p1meter-9f4ac7"); CHECK_STR(deviceIdHA, "p1meter_9f4ac7"); CHECK_STR(uniquePrefix, "p1_9f4ac7_");
    reset(); identitySetup(true);                          // na instellen WiFi/MQTT: blijft uniek
    CHECK(!legacyIdentity); CHECK_STR(deviceName, "p1meter-9f4ac7");

    // Naam wijzigen: hostname verandert, HA id blijft (geen dubbel apparaat in HA)
    write_eeprom(EEPROM_ADDR_DEVICE_NAME, 32, String("p1meter-zolder")); reset(); identitySetup(true);
    CHECK_STR(deviceName, "p1meter-zolder"); CHECK_STR(deviceIdHA, "p1meter_9f4ac7");

    // Validatie van de naam
    CHECK(validDeviceName("p1meter-zolder")); CHECK(!validDeviceName("P1Meter")); CHECK(!validDeviceName("-abc"));
    CHECK(!validDeviceName("ab")); CHECK(!validDeviceName("abc-")); CHECK(!validDeviceName("met spatie"));
    return finish("test_identity");
}
