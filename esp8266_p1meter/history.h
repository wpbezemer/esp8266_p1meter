// history.h — Vandaag, gisteren en de laatste 24 uur.
//
// Dag- en uurgrenzen komen uit de tijd van de meter (0-0:1.0.0, YYMMDDhhmmssX), dus er
// is geen klok of internet nodig. We bewaren meterstanden (niet de verschillen): de
// beginstand van vandaag, het totaal van gisteren en de stand op het begin van elk uur.
// De browser rekent de verschillen uit.
//
// Opslag: RAM (~460 bytes) en het bestand /history.bin, alleen geschreven bij een nieuw
// uur of een nieuwe dag (24x per dag).
#pragma once

#define HIST_HOURS 25
#define HIST_MAGIC 0x31483150UL   // "P1H1"
#define HIST_FILE  "/history.bin"

struct HistSnap {
    int32_t idx;              // uur-index: dagen sinds 1-1-2000 * 24 + uur
    int32_t imp, exp, gas;    // meterstanden op het begin van dat uur (Wh, Wh, dm3)
};

struct HistState {
    uint32_t magic;
    int32_t  dayIdx;                          // dag van de beginstand (-1 = nog niet bekend)
    int32_t  dayStartImp, dayStartExp, dayStartGas;
    int32_t  dayStartMin;                     // minuut van de dag waarop die is vastgelegd (0 = hele dag)
    int32_t  ydayIdx;                         // dag van het totaal van gisteren (-1 = onbekend)
    int32_t  ydayImp, ydayExp, ydayGas;       // verbruik gisteren (verschillen)
    int32_t  ydayFromMin;                     // gisteren pas gemeten vanaf deze minuut
    int32_t  nHours;                          // aantal geldige uurstanden in hours[]
    HistSnap hours[HIST_HOURS];               // oudste eerst
    uint32_t checksum;
};

HistState hist;

uint32_t histChecksum(const HistState &h) {
    const uint8_t *p = (const uint8_t *)&h;
    uint32_t c = 2166136261UL;                             // FNV-1a over alles behalve checksum
    for (size_t i = 0; i < offsetof(HistState, checksum); i++) { c ^= p[i]; c *= 16777619UL; }
    return c;
}

void histReset(HistState &h) {
    memset(&h, 0, sizeof(h));
    h.magic   = HIST_MAGIC;
    h.dayIdx  = -1;
    h.ydayIdx = -1;
}

// Dagen sinds 1-1-2000 (gregoriaanse kalender)
int32_t histDayNumber(int y, int m, int d) {
    y -= m <= 2;
    const int32_t era = (y >= 0 ? y : y - 399) / 400;
    const int32_t yoe = y - era * 400;
    const int32_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468 - 10957;            // 719468: 0000-03-01 -> 1970, 10957: 1970 -> 2000
}

// "YYMMDDhhmmssX" -> dagnummer, uur en minuut. false bij een ongeldige tijd.
bool histParseTime(const char *t, int32_t &day, int &hour, int &minute) {
    if (strlen(t) < 12) return false;
    for (int i = 0; i < 12; i++) if (t[i] < '0' || t[i] > '9') return false;
    const int yy = (t[0]-'0')*10 + (t[1]-'0'), mo = (t[2]-'0')*10 + (t[3]-'0'), dd = (t[4]-'0')*10 + (t[5]-'0');
    hour   = (t[6]-'0')*10 + (t[7]-'0');
    minute = (t[8]-'0')*10 + (t[9]-'0');
    if (mo < 1 || mo > 12 || dd < 1 || dd > 31 || hour > 23 || minute > 59) return false;
    day = histDayNumber(2000 + yy, mo, dd);
    return true;
}

// Verwerk de standen van een geldig telegram. true = gewijzigd, opslaan.
bool histUpdate(HistState &h, const char *ts, long imp, long exp, long gas) {
    int32_t day; int hour, minute;
    if (!histParseTime(ts, day, hour, minute)) return false;
    if (imp <= 0) return false;                             // telegram zonder meterstanden
    bool changed = false;

    // Nieuwe dag: totaal van gisteren vastleggen en de beginstand verzetten
    if (day != h.dayIdx) {
        if (h.dayIdx >= 0 && day == h.dayIdx + 1) {
            const long di = imp - h.dayStartImp, de = exp - h.dayStartExp, dg = gas - h.dayStartGas;
            if (di >= 0 && de >= 0 && dg >= 0) {
                h.ydayIdx = h.dayIdx; h.ydayImp = di; h.ydayExp = de; h.ydayGas = dg;
                h.ydayFromMin = h.dayStartMin;
            } else {
                h.ydayIdx = -1;                             // teller terug: andere meter
            }
        } else {
            h.ydayIdx = -1;                                 // dag(en) overgeslagen of klok terug
        }
        h.dayIdx = day;
        h.dayStartImp = imp; h.dayStartExp = exp; h.dayStartGas = gas;
        h.dayStartMin = hour * 60 + minute;
        changed = true;
    } else if (imp < h.dayStartImp || exp < h.dayStartExp || gas < h.dayStartGas) {
        // Teller lager dan de beginstand (andere meter): vanaf nu opnieuw tellen
        h.dayStartImp = imp; h.dayStartExp = exp; h.dayStartGas = gas;
        h.dayStartMin = hour * 60 + minute;
        h.nHours = 0;
        changed = true;
    }

    // Nieuw uur: stand vastleggen
    const int32_t hidx = day * 24 + hour;
    const int32_t last = h.nHours ? h.hours[h.nHours - 1].idx : -1;
    if (hidx != last) {
        if (h.nHours && hidx < last) {
            if (last - hidx <= 1) return changed;           // wintertijd: het uur 02 komt twee keer
            h.nHours = 0;                                   // klok ver terug: opnieuw beginnen
        }
        if (h.nHours == HIST_HOURS) {
            memmove(&h.hours[0], &h.hours[1], sizeof(HistSnap) * (HIST_HOURS - 1));
            h.nHours--;
        }
        HistSnap &s = h.hours[h.nHours++];
        s.idx = hidx; s.imp = imp; s.exp = exp; s.gas = gas;
        changed = true;
    }
    return changed;
}

// Geldige opgeslagen staat? (magic, aantal en checksum)
bool histValid(const HistState &h) {
    return h.magic == HIST_MAGIC && h.nHours >= 0 && h.nHours <= HIST_HOURS && h.checksum == histChecksum(h);
}

#ifndef P1_HOST_TEST
void histSave() {
    hist.checksum = histChecksum(hist);
    File f = LittleFS.open(HIST_FILE, "w");
    if (!f) return;
    f.write((const uint8_t *)&hist, sizeof(hist));
    f.close();
}

void histLoad() {
    histReset(hist);
    File f = LittleFS.open(HIST_FILE, "r");
    if (!f) return;
    HistState tmp;
    const size_t n = f.read((uint8_t *)&tmp, sizeof(tmp));
    f.close();
    if (n == sizeof(tmp) && histValid(tmp)) hist = tmp;
}

// GET /api/history — standen voor vandaag, gisteren en de laatste 24 uur
void handleApiHistory(AsyncWebServerRequest *request) {
    AsyncResponseStream *resp = request->beginResponseStream("application/json");
    int32_t day = -1; int hour = 0, minute = 0;
    const bool haveTime = histParseTime(DSRMTIMESTAMP, day, hour, minute);
    resp->print(F("{\"now\":"));
    if (haveTime && stats.telegramsOk) {
        resp->printf_P(PSTR("{\"day\":%ld,\"hour\":%d,\"min\":%d,\"imp\":%ld,\"exp\":%ld,\"gas\":%ld}"),
            (long)day, hour, minute, CONSUMPTION_LOW_TARIF + CONSUMPTION_HIGH_TARIF,
            RETURNDELIVERY_LOW_TARIF + RETURNDELIVERY_HIGH_TARIF, GAS_METER_M3);
    } else resp->print(F("null"));
    resp->print(F(",\"today\":"));
    if (hist.dayIdx >= 0) resp->printf_P(PSTR("{\"day\":%ld,\"from\":%ld,\"imp\":%ld,\"exp\":%ld,\"gas\":%ld}"),
        (long)hist.dayIdx, (long)hist.dayStartMin, (long)hist.dayStartImp, (long)hist.dayStartExp, (long)hist.dayStartGas);
    else resp->print(F("null"));
    resp->print(F(",\"yday\":"));
    if (hist.ydayIdx >= 0) resp->printf_P(PSTR("{\"day\":%ld,\"from\":%ld,\"imp\":%ld,\"exp\":%ld,\"gas\":%ld}"),
        (long)hist.ydayIdx, (long)hist.ydayFromMin, (long)hist.ydayImp, (long)hist.ydayExp, (long)hist.ydayGas);
    else resp->print(F("null"));
    resp->print(F(",\"hours\":["));
    for (int i = 0; i < hist.nHours; i++) {
        const HistSnap &s = hist.hours[i];
        resp->printf_P(PSTR("%s[%ld,%ld,%ld,%ld]"), i ? "," : "", (long)s.idx, (long)s.imp, (long)s.exp, (long)s.gas);
    }
    resp->print(F("]}"));
    request->send(resp);
}
#endif
