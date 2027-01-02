// Tests voor vandaag / gisteren / laatste 24 uur (history.h)
#define P1_HOST_TEST
#include "stubs.h"
#include <cstddef>

//@@GENERATED@@

static char ts[16];
static const char *T(int yy, int mo, int dd, int h, int mi, char dst = 'W') {
    snprintf(ts, sizeof(ts), "%02d%02d%02d%02d%02d00%c", yy, mo, dd, h, mi, dst);
    return ts;
}

int main() {
    // --- datum en tijd ---
    CHECK_EQ(histDayNumber(2000, 1, 1), 0);
    CHECK_EQ(histDayNumber(2000, 3, 1), 60);          // 2000 is een schrikkeljaar
    CHECK_EQ(histDayNumber(2024, 2, 29), 8825);
    CHECK_EQ(histDayNumber(2027, 1, 2), 9863);
    int32_t d; int h, m;
    CHECK(histParseTime("270102142617W", d, h, m)); CHECK_EQ(d, 9863); CHECK_EQ(h, 14); CHECK_EQ(m, 26);
    CHECK(!histParseTime("2701021426", d, h, m));       // te kort
    CHECK(!histParseTime("27010214x617W", d, h, m));    // geen cijfer
    CHECK(!histParseTime("271302142617W", d, h, m));    // maand 13
    CHECK(!histParseTime("270102252617W", d, h, m));    // uur 25

    // --- eerste start midden op de dag ---
    HistState s; histReset(s);
    CHECK(histUpdate(s, T(27,1,1,14,32), 1000000, 500000, 20000) != 0);
    CHECK_EQ(s.dayIdx, 9862); CHECK_EQ(s.dayStartMin, 14 * 60 + 32); CHECK_EQ(s.ydayIdx, -1);
    CHECK_EQ(s.nHours, 1); CHECK_EQ(s.hours[0].idx, 9862 * 24 + 14);
    // zelfde uur: niets opslaan
    CHECK(!histUpdate(s, T(27,1,1,14,59), 1000100, 500000, 20000));
    CHECK_EQ(s.nHours, 1);
    // telegram zonder standen of zonder geldige tijd: negeren
    CHECK(!histUpdate(s, T(27,1,1,15,0), 0, 0, 0));
    CHECK(!histUpdate(s, "", 1000200, 500000, 20000));

    // --- elk uur tot over middernacht ---
    long imp = 1000100, exp = 500000, gas = 20000;
    for (int hr = 15; hr <= 23; hr++) { imp += 400; exp += 100; gas += 50; CHECK(histUpdate(s, T(27,1,1,hr,0), imp, exp, gas)); }
    CHECK_EQ(s.nHours, 10);
    imp += 300; gas += 20;
    CHECK(histUpdate(s, T(27,1,2,0,0), imp, exp, gas));            // middernacht
    CHECK_EQ(s.ydayIdx, 9862);
    CHECK_EQ(s.ydayImp, imp - 1000000);
    CHECK_EQ(s.ydayExp, exp - 500000);
    CHECK_EQ(s.ydayGas, gas - 20000);
    CHECK_EQ(s.ydayFromMin, 14 * 60 + 32);                         // gisteren pas vanaf 14:32
    CHECK_EQ(s.dayIdx, 9863); CHECK_EQ(s.dayStartMin, 0);
    CHECK_EQ(s.dayStartImp, imp);
    CHECK_EQ(s.nHours, 11);

    // --- een hele dag later: gisteren is een volle dag ---
    for (int hr = 1; hr <= 23; hr++) { imp += 250; histUpdate(s, T(27,1,2,hr,0), imp, exp, gas); }
    const long startDay2 = s.dayStartImp;
    imp += 250;
    histUpdate(s, T(27,1,3,0,0), imp, exp, gas);
    CHECK_EQ(s.ydayIdx, 9863); CHECK_EQ(s.ydayFromMin, 0); CHECK_EQ(s.ydayImp, imp - startDay2);
    // de ring houdt de laatste 25 uur, oudste eerst
    CHECK_EQ(s.nHours, HIST_HOURS);
    CHECK_EQ(s.hours[HIST_HOURS - 1].idx, 9864 * 24 + 0);
    CHECK_EQ(s.hours[0].idx, 9864 * 24 - 24);
    for (int i = 1; i < HIST_HOURS; i++) CHECK_EQ(s.hours[i].idx, s.hours[i - 1].idx + 1);

    // --- opslaan en weer inlezen (herstart) ---
    s.checksum = histChecksum(s);
    HistState copy; memcpy(&copy, &s, sizeof(s));
    CHECK(histValid(copy));
    copy.hours[3].imp ^= 1;                                        // beschadigd bestand
    CHECK(!histValid(copy));
    HistState fresh; histReset(fresh); fresh.checksum = histChecksum(fresh);
    CHECK(histValid(fresh));
    copy = s; copy.magic = 0; CHECK(!histValid(copy));

    // --- ESP een dag uit: gisteren onbekend, uren met een gat ---
    HistState g = s;
    imp += 5000;
    CHECK(histUpdate(g, T(27,1,5,9,15), imp, exp, gas));
    CHECK_EQ(g.ydayIdx, -1); CHECK_EQ(g.dayIdx, 9866); CHECK_EQ(g.dayStartMin, 9 * 60 + 15);
    CHECK_EQ(g.hours[g.nHours - 1].idx, 9866 * 24 + 9);
    CHECK(g.hours[g.nHours - 1].idx - g.hours[g.nHours - 2].idx > 1);   // gat: browser laat het leeg

    // --- wintertijd: 02:00 komt twee keer, geen reset ---
    HistState w; histReset(w);
    histUpdate(w, T(26,10,25,1,0,'S'), 100000, 0, 0);
    histUpdate(w, T(26,10,25,2,0,'S'), 100100, 0, 0);
    histUpdate(w, T(26,10,25,2,59,'S'), 100200, 0, 0);
    CHECK(!histUpdate(w, T(26,10,25,2,0,'W'), 100300, 0, 0));    // tweede keer 02:00
    CHECK_EQ(w.nHours, 2);
    CHECK(histUpdate(w, T(26,10,25,3,0,'W'), 100400, 0, 0));
    CHECK_EQ(w.nHours, 3);

    // --- zomertijd: 02:00 wordt overgeslagen (gewoon een gat) ---
    HistState z; histReset(z);
    histUpdate(z, T(27,3,28,1,0,'W'), 100000, 0, 0);
    histUpdate(z, T(27,3,28,3,0,'S'), 100100, 0, 0);
    CHECK_EQ(z.nHours, 2); CHECK_EQ(z.hours[1].idx - z.hours[0].idx, 2);

    // --- andere meter: teller lager dan de beginstand ---
    HistState r = s;
    CHECK(histUpdate(r, T(27,1,3,5,0), 1000, 0, 0));
    CHECK_EQ(r.dayStartImp, 1000); CHECK_EQ(r.nHours, 1);
    CHECK_EQ(r.dayStartMin, 5 * 60);

    // --- klok ver terug: opnieuw beginnen ---
    HistState b = s;
    CHECK(histUpdate(b, T(27,1,1,10,0), imp + 10, exp, gas));
    CHECK_EQ(b.ydayIdx, -1); CHECK_EQ(b.nHours, 1);

    // --- nieuwe dag wordt gemeld, een nieuw uur niet ---
    HistState f; histReset(f);
    CHECK_EQ(histUpdate(f, T(27,1,31,22,0), 5000, 0, 0), HIST_CHANGED | HIST_NEWDAY);
    CHECK_EQ(histUpdate(f, T(27,1,31,23,0), 5100, 0, 0), HIST_CHANGED);
    CHECK_EQ(histUpdate(f, T(27,1,31,23,30), 5150, 0, 0), 0);
    CHECK_EQ(histUpdate(f, T(27,2,1,0,0), 5200, 0, 0), HIST_CHANGED | HIST_NEWDAY);

    // --- datum terug uit een dagnummer, en maandnummer ---
    int yy, mm, dd;
    for (int32_t k : {0, 59, 60, 365, 8825, 9863, 10000, 36524}) {
        histCivil(k, yy, mm, dd);
        CHECK_EQ(histDayNumber(yy, mm, dd), k);
    }
    histCivil(9863, yy, mm, dd); CHECK(yy == 2027 && mm == 1 && dd == 2);
    CHECK_EQ(histMonthOfDay(9863), 27 * 12 + 0);
    CHECK_EQ(histMonthOfDay(histDayNumber(2027, 2, 1)), 27 * 12 + 1);

    // --- beginstand van dag en maand ---
    HistRec dr = histDayRec(f);
    CHECK(dr.idx == histDayNumber(2027, 2, 1) && dr.imp == 5200 && dr.from == 0);
    HistRec mr = histMonthRec(f);
    CHECK(mr.idx == 27 * 12 + 1 && mr.imp == 5200 && mr.from == 0);
    HistState mid; histReset(mid);
    histUpdate(mid, T(27,1,2,16,39), 7000, 0, 0);
    CHECK_EQ(histDayRec(mid).from, 16 * 60 + 39);
    CHECK_EQ(histMonthRec(mid).from, 1 * 1440 + 16 * 60 + 39);    // 2 januari 16:39

    // --- reeks van beginstanden: dubbele overslaan, oudste eruit ---
    HistRec ring[4]; int nr = 0;
    CHECK(histRingPush(ring, nr, 4, {10, 1, 0, 0, 0}));
    CHECK(!histRingPush(ring, nr, 4, {10, 2, 0, 0, 0}));            // zelfde dag (herstart)
    CHECK(!histRingPush(ring, nr, 4, {9, 2, 0, 0, 0}));             // klok terug
    for (int k = 11; k <= 15; k++) CHECK(histRingPush(ring, nr, 4, {k, k, 0, 0, 0}));
    CHECK_EQ(nr, 4); CHECK_EQ(ring[0].idx, 12); CHECK_EQ(ring[3].idx, 15);
    CHECK_EQ(sizeof(HistRec), 20u);

    printf("HistState: %d bytes\n", (int)sizeof(HistState));
    CHECK(sizeof(HistState) < 512);
    return finish("test_history");
}
