// powerlog.h — Storingslogboek: de lange stroomstoringen die de meter zelf bijhoudt.
//
// Regel 1-0:99.97.0(n)(0-0:96.7.19)(eindtijd)(duur*s)(eindtijd)(duur*s)...
// Die regel kan langer zijn dan de regelbuffer en komt dan in stukken binnen. De parser
// leest daarom teken voor teken en onthoudt zijn toestand tussen de stukken.
#pragma once

#define POWERLOG_MAX 10               // de meter bewaart er maximaal 10

struct PowerFailure {
    char ts[14];                      // eindtijd YYMMDDhhmmssX
    uint32_t dur;                     // duur in seconden
};

PowerFailure powerLog[POWERLOG_MAX];
uint8_t powerLogCount = 0;
bool    powerLogSeen  = false;        // de meter stuurt de regel
bool    powerLogDirty = false;        // lijst veranderd: opnieuw publiceren

// Parsertoestand (ook tussen stukken van een regel)
static bool    plActive = false, plInParen = false, plChanged = false;
static uint8_t plTok = 0, plLen = 0, plIdx = 0;
static char    plBuf[16];

static void plToken() {
    plBuf[plLen] = 0;
    if (plTok >= 2) {                                   // 0 = aantal, 1 = id, daarna paren
        const uint8_t e = (plTok - 2) / 2;
        if (e < POWERLOG_MAX) {
            PowerFailure &p = powerLog[e];
            if ((plTok - 2) % 2 == 0) {                 // eindtijd
                if (strncmp(p.ts, plBuf, sizeof(p.ts)) != 0) { plChanged = true; strlcpy(p.ts, plBuf, sizeof(p.ts)); }
            } else {                                    // duur, bv. 0000000240*s
                const uint32_t d = strtoul(plBuf, nullptr, 10);
                if (p.dur != d) { plChanged = true; p.dur = d; }
                plIdx = e + 1;
            }
        }
    }
    plTok++;
    plLen = 0;
}

// Begin van een regel: is het de storingslog?
void powerLogBegin(const char *line) {
    plActive = strncmp(line, "1-0:99.97.0", 11) == 0;
    if (!plActive) return;
    plInParen = plChanged = false;
    plTok = plLen = plIdx = 0;
}

bool powerLogActive() { return plActive; }

// Een stuk van de regel verwerken; lineEnd = dit stuk sluit de regel af
void powerLogFeed(const char *s, int len, bool lineEnd) {
    if (!plActive) return;
    for (int i = 0; i < len; i++) {
        const char c = s[i];
        if (c == '(') { plInParen = true; plLen = 0; }
        else if (c == ')') { if (plInParen) plToken(); plInParen = false; }
        else if (plInParen && plLen < sizeof(plBuf) - 1) plBuf[plLen++] = c;
    }
    if (!lineEnd) return;
    plActive = false;
    if (plTok < 2) return;                              // geen geldige regel
    powerLogSeen = true;
    if (plIdx != powerLogCount) plChanged = true;
    powerLogCount = plIdx;
    for (uint8_t e = plIdx; e < POWERLOG_MAX; e++) { powerLog[e].ts[0] = 0; powerLog[e].dur = 0; }
    if (plChanged) powerLogDirty = true;
}

// Index van de meest recente storing (-1 = geen). Volgorde in het telegram is niet vast.
int powerLogLatest() {
    int best = -1;
    for (uint8_t e = 0; e < powerLogCount; e++)
        if (best < 0 || strncmp(powerLog[e].ts, powerLog[best].ts, 12) > 0) best = e;
    return best;
}

// Metertijd als ISO 8601 met tijdzone (NL/BE: S = +02:00, W = +01:00). false = ongeldig.
bool meterTimeIso(const char *ts, char *out, size_t size) {
    if (strlen(ts) < 12) return false;
    for (int k = 0; k < 12; k++) if (!isdigit((unsigned char)ts[k])) return false;
    snprintf(out, size, "20%.2s-%.2s-%.2sT%.2s:%.2s:%.2s%s", ts, ts + 2, ts + 4, ts + 6, ts + 8, ts + 10,
             ts[12] == 'S' ? "+02:00" : ts[12] == 'W' ? "+01:00" : "");
    return true;
}
