#pragma once
// **********************************
// * Improv Serial                  *
// **********************************
// WiFi instellen via de USB kabel, direct na het installeren via de installatiepagina
// (ESP Web Tools). Protocol: https://www.improv-wifi.com/serial/
//
// Alleen actief bij het opstarten zolang er géén WiFi gegevens zijn opgeslagen. Daarna
// start, als het niet gelukt is, gewoon het setup netwerk (WiFiManager) als reserve.
//
// ESP8266: via de UART (USB-serieel chip); de P1 kabel zit dan nog niet aan.
// ESP32-C3: via de ingebouwde USB (Serial), de P1 data gebruikt Serial1.

#define IMPROV_SERIAL        Serial
#define IMPROV_WAIT_MS       20000UL   // zo lang luisteren na het opstarten
#define IMPROV_EXTEND_MS     180000UL  // na contact met de installatiepagina langer wachten
#define IMPROV_CONNECT_MS    20000UL   // max. tijd om met het opgegeven WiFi te verbinden

enum ImprovType : uint8_t { IMPROV_CURRENT_STATE = 0x01, IMPROV_ERROR_STATE = 0x02, IMPROV_RPC = 0x03, IMPROV_RPC_RESULT = 0x04 };
enum ImprovState : uint8_t { IMPROV_STATE_READY = 0x02, IMPROV_STATE_PROVISIONING = 0x03, IMPROV_STATE_PROVISIONED = 0x04 };
enum ImprovError : uint8_t { IMPROV_ERR_NONE = 0x00, IMPROV_ERR_INVALID_RPC = 0x01, IMPROV_ERR_UNKNOWN_RPC = 0x02,
                             IMPROV_ERR_UNABLE_TO_CONNECT = 0x03, IMPROV_ERR_UNKNOWN = 0xFF };
enum ImprovCommand : uint8_t { IMPROV_CMD_WIFI_SETTINGS = 0x01, IMPROV_CMD_GET_STATE = 0x02,
                               IMPROV_CMD_GET_INFO = 0x03, IMPROV_CMD_GET_NETWORKS = 0x04 };

// Pakket: "IMPROV" + versie(1) + type + lengte + data + checksum (som van alle bytes)
void improvSend(uint8_t type, const uint8_t *data, uint8_t len) {
    uint8_t hdr[9] = {'I', 'M', 'P', 'R', 'O', 'V', 1, type, len};
    uint8_t sum = 0;
    for (uint8_t b : hdr) sum += b;
    for (uint8_t i = 0; i < len; i++) sum += data[i];
    IMPROV_SERIAL.write(hdr, sizeof(hdr));
    if (len) IMPROV_SERIAL.write(data, len);
    IMPROV_SERIAL.write(sum);
    IMPROV_SERIAL.write((uint8_t)'\n');
    IMPROV_SERIAL.flush();
}

void improvSendState(uint8_t state) { improvSend(IMPROV_CURRENT_STATE, &state, 1); }
void improvSendError(uint8_t err)   { improvSend(IMPROV_ERROR_STATE, &err, 1); }

// RPC resultaat: commando + totale lengte + per string: lengte + tekst
void improvSendResult(uint8_t cmd, const char *const *strs, uint8_t count) {
    uint8_t buf[250];
    uint8_t n = 2;
    for (uint8_t i = 0; i < count; i++) {
        size_t l = strlen(strs[i]);
        if (n + 1 + l > sizeof(buf)) break;
        buf[n++] = (uint8_t)l;
        memcpy(buf + n, strs[i], l);
        n += l;
    }
    buf[0] = cmd;
    buf[1] = n - 2;
    improvSend(IMPROV_RPC_RESULT, buf, n);
}

static bool improvProvisioned = false;

String improvUrl() { return String("http://") + WiFi.localIP().toString() + "/settings"; }

// Eén RPC commando afhandelen (data = commando, lengte, inhoud)
void improvHandleRpc(const uint8_t *d, uint8_t len) {
    if (len < 2 || d[1] + 2 > len) { improvSendError(IMPROV_ERR_INVALID_RPC); return; }
    const uint8_t cmd = d[0];
    const uint8_t *p = d + 2;
    const uint8_t plen = d[1];

    switch (cmd) {
    case IMPROV_CMD_GET_STATE:
        improvSendState(improvProvisioned ? IMPROV_STATE_PROVISIONED : IMPROV_STATE_READY);
        if (improvProvisioned) {
            String url = improvUrl();
            const char *s[] = {url.c_str()};
            improvSendResult(IMPROV_CMD_GET_STATE, s, 1);
        }
        break;

    case IMPROV_CMD_GET_INFO: {
        const char *s[] = {"tedzor P1 meter", APPVERSION, P1_CHIP_NAME, deviceName};
        improvSendResult(IMPROV_CMD_GET_INFO, s, 4);
        break;
    }

    case IMPROV_CMD_GET_NETWORKS: {
        int found = WiFi.scanNetworks();
        for (int i = 0; i < found; i++) {
            String ssid = WiFi.SSID(i);
            if (ssid.length() == 0) continue;
            bool dup = false;                                   // elk netwerk één keer
            for (int j = 0; j < i; j++) if (WiFi.SSID(j) == ssid) { dup = true; break; }
            if (dup) continue;
            char rssi[8];
            snprintf(rssi, sizeof(rssi), "%d", (int)WiFi.RSSI(i));
            const char *s[] = {ssid.c_str(), rssi, (int)WiFi.encryptionType(i) == (int)WIFI_OPEN_AUTH ? "NO" : "YES"};
            improvSendResult(IMPROV_CMD_GET_NETWORKS, s, 3);
        }
        improvSendResult(IMPROV_CMD_GET_NETWORKS, nullptr, 0);  // einde van de lijst
        WiFi.scanDelete();
        break;
    }

    case IMPROV_CMD_WIFI_SETTINGS: {
        if (plen < 1) { improvSendError(IMPROV_ERR_INVALID_RPC); return; }
        const uint8_t slen = p[0];
        if (1 + slen + 1 > plen) { improvSendError(IMPROV_ERR_INVALID_RPC); return; }
        const uint8_t pwlen = p[1 + slen];
        if (1 + slen + 1 + pwlen > plen || slen == 0 || slen > 32 || pwlen > 64) { improvSendError(IMPROV_ERR_INVALID_RPC); return; }
        char ssid[33], pass[65];
        memcpy(ssid, p + 1, slen);              ssid[slen] = '\0';
        memcpy(pass, p + 2 + slen, pwlen);      pass[pwlen] = '\0';

        improvSendState(IMPROV_STATE_PROVISIONING);
        WiFi.persistent(true);                  // gegevens bewaren, ook na herstart
        WiFi.begin(ssid, pass);
        const unsigned long t0 = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - t0 < IMPROV_CONNECT_MS) delay(100);

        if (WiFi.status() == WL_CONNECTED) {
            improvProvisioned = true;
            improvSendState(IMPROV_STATE_PROVISIONED);
            String url = improvUrl();
            const char *s[] = {url.c_str()};
            improvSendResult(IMPROV_CMD_WIFI_SETTINGS, s, 1);
        } else {
            improvSendError(IMPROV_ERR_UNABLE_TO_CONNECT);
            improvSendState(IMPROV_STATE_READY);
        }
        break;
    }

    default:
        improvSendError(IMPROV_ERR_UNKNOWN_RPC);
        break;
    }
}

// Bytes van de seriële poort verwerken. Geeft true als er een geldig pakket was.
// Andere data (bootloader tekst, ruis) wordt overgeslagen.
static uint8_t improvBuf[256];
static uint16_t improvLen = 0;

bool improvFeed(uint8_t b) {
    static const uint8_t magic[6] = {'I', 'M', 'P', 'R', 'O', 'V'};
    if (improvLen < 6) {
        if (b != magic[improvLen]) { improvLen = (b == 'I') ? 1 : 0; if (improvLen) improvBuf[0] = b; return false; }
        improvBuf[improvLen++] = b;
        return false;
    }
    improvBuf[improvLen++] = b;
    if (improvLen < 9) return false;
    const uint16_t total = 9 + improvBuf[8] + 1;
    if (improvLen < total) return false;

    improvLen = 0;
    uint8_t sum = 0;
    for (uint16_t i = 0; i < total - 1; i++) sum += improvBuf[i];
    if (sum != improvBuf[total - 1] || improvBuf[6] != 1) return false;
    if (improvBuf[7] == IMPROV_RPC) improvHandleRpc(improvBuf + 9, improvBuf[8]);
    return true;
}

// Luistert na het opstarten naar de installatiepagina. true = WiFi is ingesteld en verbonden.
bool improvProvision() {
    improvProvisioned = false;
    improvLen = 0;
    unsigned long deadline = millis() + IMPROV_WAIT_MS;
    while ((long)(deadline - millis()) > 0 && !improvProvisioned) {
        while (IMPROV_SERIAL.available()) {
            if (improvFeed((uint8_t)IMPROV_SERIAL.read())) deadline = millis() + IMPROV_EXTEND_MS;
        }
        delay(10);
    }
    if (improvProvisioned) {
        // Nog even blijven antwoorden, zodat de installatiepagina de link kan ophalen
        const unsigned long t0 = millis();
        while (millis() - t0 < 2000) {
            while (IMPROV_SERIAL.available()) improvFeed((uint8_t)IMPROV_SERIAL.read());
            delay(10);
        }
    }
    return improvProvisioned;
}
