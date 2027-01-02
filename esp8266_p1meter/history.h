// history.h — Vandaag, gisteren, de laatste 24 uur, 30 dagen en 12 maanden.
//
// Dag- en uurgrenzen komen uit de tijd van de meter (0-0:1.0.0, YYMMDDhhmmssX), dus er
// is geen klok of internet nodig. We bewaren meterstanden (niet de verschillen): de
// beginstand van vandaag, het totaal van gisteren en de stand op het begin van elk uur.
// De browser rekent de verschillen uit.
//
// Opslag: RAM (~460 bytes) en het bestand /history.bin, alleen geschreven bij een nieuw
// uur of een nieuwe dag (24x per dag). Daarnaast de beginstand van elke dag (laatste 32)
// en elke maand (laatste 13) in /hist-days.bin en /hist-months.bin: geen RAM, 1x per dag
// geschreven. Verbruik per dag of maand = volgende beginstand min deze.
#pragma once

#define HIST_HOURS 25
#define HIST_MAGIC 0x31483150UL   // "P1H1"
#define HIST_FILE  "/history.bin"
#define HIST_DAYS_FILE   "/hist-days.bin"
#define HIST_MONTHS_FILE "/hist-months.bin"
#define HIST_DAYS_MAX    32
#define HIST_MONTHS_MAX  13
#define HIST_CHANGED 1            // histUpdate(): opslaan
#define HIST_NEWDAY  2            // histUpdate(): nieuwe dag begonnen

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

// Beginstand van een dag (idx = dagnummer) of maand (idx = (jaar-2000)*12 + maand-1)
struct HistRec {
    int32_t idx;
    int32_t imp, exp, gas;
    int32_t from;             // 0 = vanaf het begin; anders minuten na het begin van de dag/maand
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

// Dagnummer -> datum (omgekeerde van histDayNumber)
void histCivil(int32_t days, int &y, int &m, int &d) {
    const int32_t z = days + 10957 + 719468;
    const int32_t era = (z >= 0 ? z : z - 146096) / 146097;
    const int32_t doe = z - era * 146097;
    const int32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int32_t mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp < 10 ? mp + 3 : mp - 9;
    y = yoe + era * 400 + (m <= 2);
}

int32_t histMonthOfDay(int32_t day) {
    int y, m, d; histCivil(day, y, m, d);
    return (y - 2000) * 12 + m - 1;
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

// Verwerk de standen van een geldig telegram. HIST_CHANGED = opslaan, HIST_NEWDAY = nieuwe dag.
uint8_t histUpdate(HistState &h, const char *ts, long imp, long exp, long gas) {
    int32_t day; int hour, minute;
    if (!histParseTime(ts, day, hour, minute)) return false;
    if (imp <= 0) return false;                             // telegram zonder meterstanden
    uint8_t changed = 0;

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
        changed = HIST_CHANGED | HIST_NEWDAY;
    } else if (imp < h.dayStartImp || exp < h.dayStartExp || gas < h.dayStartGas) {
        // Teller lager dan de beginstand (andere meter): vanaf nu opnieuw tellen
        h.dayStartImp = imp; h.dayStartExp = exp; h.dayStartGas = gas;
        h.dayStartMin = hour * 60 + minute;
        h.nHours = 0;
        changed = HIST_CHANGED;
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
        changed |= HIST_CHANGED;
    }
    return changed;
}

// Geldige opgeslagen staat? (magic, aantal en checksum)
bool histValid(const HistState &h) {
    return h.magic == HIST_MAGIC && h.nHours >= 0 && h.nHours <= HIST_HOURS && h.checksum == histChecksum(h);
}

// Voeg een beginstand toe aan een reeks (oudste eerst, max. records). false = er was al
// een stand voor deze (of een latere) dag of maand.
bool histRingPush(HistRec *a, int &n, int max, const HistRec &r) {
    if (n && r.idx <= a[n - 1].idx) return false;
    if (n == max) { memmove(&a[0], &a[1], sizeof(HistRec) * (max - 1)); n--; }
    a[n++] = r;
    return true;
}

// Beginstand van de huidige dag en maand, uit de staat van vandaag
HistRec histDayRec(const HistState &h) {
    return { h.dayIdx, h.dayStartImp, h.dayStartExp, h.dayStartGas, h.dayStartMin };
}
HistRec histMonthRec(const HistState &h) {
    int y, m, d; histCivil(h.dayIdx, y, m, d);
    const int32_t from = (d - 1) * 1440 + h.dayStartMin;
    return { (y - 2000) * 12 + m - 1, h.dayStartImp, h.dayStartExp, h.dayStartGas, from };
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

// Reeks beginstanden lezen en schrijven (bestand = records achter elkaar)
int histFileRead(const char *name, HistRec *a, int max) {
    File f = LittleFS.open(name, "r");
    if (!f) return 0;
    int n = 0;
    while (n < max && f.read((uint8_t *)&a[n], sizeof(HistRec)) == sizeof(HistRec)) n++;
    f.close();
    return n;
}

void histFileAdd(const char *name, int max, const HistRec &r) {
    HistRec *a = (HistRec *)malloc(sizeof(HistRec) * max);
    if (!a) return;
    int n = histFileRead(name, a, max);
    if (histRingPush(a, n, max, r)) {
        File f = LittleFS.open(name, "w");
        if (f) { f.write((const uint8_t *)a, sizeof(HistRec) * n); f.close(); }
    }
    free(a);
}

// Na een nieuwe dag, en één keer na het opstarten: beginstand van vandaag en deze maand
// vastleggen (dubbele worden overgeslagen). Ook na een update vanaf 2.17.0 is "deze maand"
// zo meteen bekend, vanaf de beginstand van vandaag.
void histRecord() {
    if (hist.dayIdx < 0) return;
    histFileAdd(HIST_DAYS_FILE,   HIST_DAYS_MAX,   histDayRec(hist));
    histFileAdd(HIST_MONTHS_FILE, HIST_MONTHS_MAX, histMonthRec(hist));
}

// Records van een bestand als JSON-lijst, zonder alles in RAM te laden
void histPrintFile(Print &out, const char *name) {
    out.print('[');
    File f = LittleFS.open(name, "r");
    if (f) {
        HistRec r; bool first = true;
        while (f.read((uint8_t *)&r, sizeof(r)) == sizeof(r)) {
            out.printf_P(PSTR("%s[%ld,%ld,%ld,%ld,%ld]"), first ? "" : ",",
                (long)r.idx, (long)r.imp, (long)r.exp, (long)r.gas, (long)r.from);
            first = false;
        }
        f.close();
    }
    out.print(']');
}

// GET /api/history/long — beginstanden per dag (32) en per maand (13)
void handleApiHistoryLong(AsyncWebServerRequest *request) {
    AsyncResponseStream *resp = request->beginResponseStream("application/json");
    resp->print(F("{\"days\":"));   histPrintFile(*resp, HIST_DAYS_FILE);
    resp->print(F(",\"months\":")); histPrintFile(*resp, HIST_MONTHS_FILE);
    resp->print('}');
    request->send(resp);
}

// Eén CSV-regel met het verbruik tussen twee standen; lopende periode vanaf de live stand
void histCsvRow(Print &out, bool month, const HistRec &a, long imp, long exp, long gas, bool complete) {
    int y, m, d;
    if (month) { y = 2000 + a.idx / 12; m = a.idx % 12 + 1; out.printf_P(PSTR("month,%04d-%02d,"), y, m); }
    else { histCivil(a.idx, y, m, d); out.printf_P(PSTR("day,%04d-%02d-%02d,"), y, m, d); }
    printMilli(out, imp - a.imp); out.print(',');
    printMilli(out, exp - a.exp); out.print(',');
    printMilli(out, (imp - a.imp) - (exp - a.exp)); out.print(',');
    printMilli(out, gas - a.gas);
    out.print(complete && a.from == 0 ? F(",1\n") : F(",0\n"));
}

void histCsvFile(Print &out, const char *name, bool month) {
    const long imp = CONSUMPTION_LOW_TARIF + CONSUMPTION_HIGH_TARIF;
    const long exp = RETURNDELIVERY_LOW_TARIF + RETURNDELIVERY_HIGH_TARIF;
    File f = LittleFS.open(name, "r");
    if (!f) return;
    HistRec prev, r; bool have = false;
    while (f.read((uint8_t *)&r, sizeof(r)) == sizeof(r)) {
        if (have && r.idx == prev.idx + 1 && r.imp >= prev.imp && r.exp >= prev.exp && r.gas >= prev.gas)
            histCsvRow(out, month, prev, r.imp, r.exp, r.gas, true);
        prev = r; have = true;
    }
    f.close();
    if (have && stats.telegramsOk && imp >= prev.imp && exp >= prev.exp && GAS_METER_M3 >= prev.gas &&
        prev.idx == (month ? histMonthOfDay(hist.dayIdx) : hist.dayIdx))
        histCsvRow(out, month, prev, imp, exp, GAS_METER_M3, false);
}

// GET /api/history.csv — verbruik per dag en per maand (kWh, m3); complete=0 voor een
// lopende of niet volledig gemeten periode
void handleApiHistoryCsv(AsyncWebServerRequest *request) {
    AsyncResponseStream *resp = request->beginResponseStream("text/csv");
    resp->addHeader(F("Content-Disposition"), F("attachment; filename=\"p1meter-history.csv\""));
    resp->print(F("period,date,usage_kwh,return_kwh,net_kwh,gas_m3,complete\n"));
    histCsvFile(*resp, HIST_DAYS_FILE, false);
    histCsvFile(*resp, HIST_MONTHS_FILE, true);
    request->send(resp);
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
