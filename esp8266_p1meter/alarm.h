// alarm.h — Waarschuwingen: overbelasting per fase en (België) het capaciteitstarief.
//
// Een waarschuwing gaat pas aan als de grens ALARM_ON_DELAY achter elkaar overschreden
// is (een korte piek bij het aanslaan van een motor telt niet) en pas weer uit als de
// waarde ALARM_OFF_DELAY onder de herstelgrens blijft (geen geknipper).
#pragma once

#define ALARM_ON_DELAY  10000UL
#define ALARM_OFF_DELAY 30000UL

struct AlarmState {
    bool active;
    unsigned long since;      // millis() sinds de voorwaarde geldt (0 = niet)
    uint32_t count;           // aantal keer aangegaan sinds de start
    char lastTs[14];          // metertijd van de laatste keer
};

// Stroom van een fase in mA: de hoogste van wat de meter meldt (vaak hele ampères)
// en vermogen / spanning (verbruik + teruglevering), dat ook decimalen geeft.
long phaseMilliAmps(long reportedMa, long useW, long retW, long mV) {
    long calc = 0;
    if (mV > 0) calc = (long)(((long long)(useW + retW) * 1000000LL) / mV);
    return calc > reportedMa ? calc : reportedMa;
}

// over = boven de grens, clear = onder de herstelgrens. true = status veranderd.
bool alarmStep(AlarmState &a, bool over, bool clear, unsigned long now, const char *ts) {
    const bool cond = a.active ? clear : over;
    if (!cond) { a.since = 0; return false; }
    if (!a.since) { a.since = now ? now : 1; return false; }
    if (now - a.since < (a.active ? ALARM_OFF_DELAY : ALARM_ON_DELAY)) return false;
    a.since = 0;
    a.active = !a.active;
    if (a.active) { a.count++; snprintf(a.lastTs, sizeof(a.lastTs), "%s", ts); }
    return true;
}

// Grens uit (0): een actieve waarschuwing direct uitzetten. true = status veranderd.
bool alarmDisable(AlarmState &a) {
    a.since = 0;
    if (!a.active) return false;
    a.active = false;
    return true;
}
