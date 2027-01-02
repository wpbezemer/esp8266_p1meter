// Tests voor Improv Serial: pakketten van de installatiepagina en de antwoorden van de ESP.
#include "stubs.h"
#include <vector>
#define APPVERSION "9.9.9"
#define P1_CHIP_NAME "ESP8266"
#define WIFI_OPEN_AUTH 7
#define WL_CONNECTED 3
char deviceName[32] = "p1meter-9f4ac7";
static void delay(unsigned long ms) { g_millis += ms; }

// --- seriële poort: invoer en opgevangen uitvoer ---
static std::vector<uint8_t> g_in, g_out; static size_t g_inPos = 0;
struct FakeSerial {
    int available() { return (int)(g_in.size() - g_inPos); }
    int read() { return g_inPos < g_in.size() ? g_in[g_inPos++] : -1; }
    size_t write(uint8_t b) { g_out.push_back(b); return 1; }
    size_t write(const uint8_t *d, size_t n) { g_out.insert(g_out.end(), d, d + n); return n; }
    void flush() {}
} Serial;

// --- WiFi ---
struct IPAddress { String toString() const { return String("192.168.1.50"); } };
struct Net { const char *ssid; int rssi; int enc; };
static std::vector<Net> g_nets = {{"Thuis", -50, 3}, {"Gast", -70, 7}, {"Thuis", -80, 3}, {"", -60, 3}};
static std::string g_ssid, g_pass; static int g_status = 0;
struct {
    void persistent(bool) {}
    void begin(const char *s, const char *p) { g_ssid = s; g_pass = p; g_status = (g_pass == "geheim123") ? WL_CONNECTED : 0; }
    int status() { return g_status; }
    IPAddress localIP() { return IPAddress(); }
    int scanNetworks() { return (int)g_nets.size(); }
    String SSID(int i) { return String(g_nets[i].ssid); }
    int RSSI(int i) { return g_nets[i].rssi; }
    int encryptionType(int i) { return g_nets[i].enc; }
    void scanDelete() {}
} WiFi;

//@@GENERATED@@

// --- helpers: pakket bouwen zoals de installatiepagina, antwoorden ontleden ---
static std::vector<uint8_t> packet(uint8_t type, std::vector<uint8_t> data) {
    std::vector<uint8_t> p = {'I','M','P','R','O','V',1,type,(uint8_t)data.size()};
    p.insert(p.end(), data.begin(), data.end());
    uint8_t s = 0; for (uint8_t b : p) s += b; p.push_back(s);
    return p;
}
static std::vector<uint8_t> rpc(uint8_t cmd, std::vector<uint8_t> payload) {
    std::vector<uint8_t> d = {cmd, (uint8_t)payload.size()}; d.insert(d.end(), payload.begin(), payload.end());
    return packet(IMPROV_RPC, d);
}
struct Resp { uint8_t type; std::vector<uint8_t> data; bool sumOk; };
static std::vector<Resp> responses() {
    std::vector<Resp> r; size_t i = 0;
    while (i + 9 < g_out.size()) {
        if (memcmp(&g_out[i], "IMPROV", 6) != 0) { i++; continue; }
        uint8_t len = g_out[i + 8]; uint8_t s = 0;
        for (size_t k = i; k < i + 9 + len; k++) s += g_out[k];
        r.push_back({g_out[i + 7], std::vector<uint8_t>(g_out.begin() + i + 9, g_out.begin() + i + 9 + len), s == g_out[i + 9 + len]});
        i += 9 + len + 2;   // + checksum + '\n'
    }
    return r;
}
static std::vector<std::string> strings(const Resp &r) {   // RPC resultaat → strings
    std::vector<std::string> out; size_t i = 2;
    while (i < r.data.size()) { uint8_t l = r.data[i++]; out.push_back(std::string(r.data.begin() + i, r.data.begin() + i + l)); i += l; }
    return out;
}
static void send(const std::vector<uint8_t> &p) {
    g_in = p; g_inPos = 0; g_out.clear();
    while (Serial.available()) improvFeed((uint8_t)Serial.read());
}
static std::vector<uint8_t> bytes(const std::string &s) { return std::vector<uint8_t>(s.begin(), s.end()); }

int main() {
    printf("test_improv\n");

    // Apparaat info
    send(rpc(IMPROV_CMD_GET_INFO, {}));
    auto r = responses();
    CHECK_EQ(r.size(), 1); CHECK(r[0].sumOk); CHECK_EQ(r[0].type, IMPROV_RPC_RESULT); CHECK_EQ(r[0].data[0], IMPROV_CMD_GET_INFO);
    auto s = strings(r[0]);
    CHECK_EQ(s.size(), 4);
    CHECK(s[0] == "tedzor P1 meter" && s[1] == "9.9.9" && s[2] == "ESP8266" && s[3] == "p1meter-9f4ac7");

    // Huidige status: klaar om in te stellen
    send(rpc(IMPROV_CMD_GET_STATE, {}));
    r = responses();
    CHECK_EQ(r.size(), 1); CHECK_EQ(r[0].type, IMPROV_CURRENT_STATE); CHECK_EQ(r[0].data[0], IMPROV_STATE_READY);

    // Netwerken: dubbele en lege SSID's weg, open netwerk = "NO", lijst eindigt met een leeg resultaat
    send(rpc(IMPROV_CMD_GET_NETWORKS, {}));
    r = responses();
    CHECK_EQ(r.size(), 3);
    CHECK(strings(r[0]) == std::vector<std::string>({"Thuis", "-50", "YES"}));
    CHECK(strings(r[1]) == std::vector<std::string>({"Gast", "-70", "NO"}));
    CHECK_EQ(r[2].data.size(), 2); CHECK_EQ(r[2].data[1], 0);

    // Verkeerd wachtwoord: fout "kan niet verbinden" en weer klaar
    auto creds = [](const std::string &ssid, const std::string &pw) {
        std::vector<uint8_t> p = {(uint8_t)ssid.size()}; auto a = bytes(ssid); p.insert(p.end(), a.begin(), a.end());
        p.push_back((uint8_t)pw.size()); auto b = bytes(pw); p.insert(p.end(), b.begin(), b.end()); return p; };
    send(rpc(IMPROV_CMD_WIFI_SETTINGS, creds("Thuis", "fout")));
    r = responses();
    CHECK_EQ(r.size(), 3);
    CHECK_EQ(r[0].type, IMPROV_CURRENT_STATE); CHECK_EQ(r[0].data[0], IMPROV_STATE_PROVISIONING);
    CHECK_EQ(r[1].type, IMPROV_ERROR_STATE);   CHECK_EQ(r[1].data[0], IMPROV_ERR_UNABLE_TO_CONNECT);
    CHECK_EQ(r[2].data[0], IMPROV_STATE_READY);
    CHECK(!improvProvisioned);

    // Goed wachtwoord: verbonden + link naar de instellingenpagina
    send(rpc(IMPROV_CMD_WIFI_SETTINGS, creds("Thuis", "geheim123")));
    r = responses();
    CHECK(g_ssid == "Thuis" && g_pass == "geheim123");
    CHECK_EQ(r.size(), 3);
    CHECK_EQ(r[1].type, IMPROV_CURRENT_STATE); CHECK_EQ(r[1].data[0], IMPROV_STATE_PROVISIONED);
    CHECK_EQ(r[2].type, IMPROV_RPC_RESULT);
    CHECK(strings(r[2]) == std::vector<std::string>({"http://192.168.1.50/settings"}));
    CHECK(improvProvisioned);

    // Ruis (bootloader tekst) en een pakket met foute checksum worden genegeerd
    auto p = rpc(IMPROV_CMD_GET_INFO, {}); p.back() ^= 0xFF;
    std::vector<uint8_t> noise = bytes("ets Jan  8 2013,rst cause:2, IMPRO\r\n");
    noise.insert(noise.end(), p.begin(), p.end());
    auto good = rpc(IMPROV_CMD_GET_STATE, {}); noise.insert(noise.end(), good.begin(), good.end());
    send(noise);
    r = responses();
    CHECK_EQ(r.size(), 2);                                     // alleen het goede pakket beantwoord
    CHECK_EQ(r[0].data[0], IMPROV_STATE_PROVISIONED);

    // Onbekend commando en kapot RPC pakket
    send(rpc(0x7F, {}));
    r = responses(); CHECK_EQ(r.size(), 1); CHECK_EQ(r[0].type, IMPROV_ERROR_STATE); CHECK_EQ(r[0].data[0], IMPROV_ERR_UNKNOWN_RPC);
    send(packet(IMPROV_RPC, {IMPROV_CMD_WIFI_SETTINGS, 20, 5}));  // lengte klopt niet
    r = responses(); CHECK_EQ(r.size(), 1); CHECK_EQ(r[0].data[0], IMPROV_ERR_INVALID_RPC);

    return finish("test_improv");
}
