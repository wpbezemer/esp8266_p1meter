// Tests voor het storingslogboek (powerlog.h): regel 1-0:99.97.0, ook in stukken
#include "stubs.h"

//@@GENERATED@@

// Regel voeden zoals read_p1_hardwareserial dat doet: in stukken van max. 'chunk' tekens
static void feed(const char *line, int chunk) {
    const int total = (int)strlen(line);
    for (int pos = 0; pos < total || total == 0; pos += chunk) {
        char buf[200];
        int n = total - pos < chunk ? total - pos : chunk;
        memcpy(buf, line + pos, n); buf[n] = 0;
        const bool last = pos + n >= total;
        if (pos == 0) powerLogBegin(buf);
        if (powerLogActive()) powerLogFeed(buf, n, last);
        if (total == 0) break;
    }
}

static const char *TEN =
    "1-0:99.97.0(10)(0-0:96.7.19)"
    "(190214104545W)(0000000456*s)(190506091200S)(0000012345*s)(200101000130W)(0000000061*s)"
    "(200815143000S)(0000003600*s)(210303101010W)(0000000240*s)(211111111111W)(0000000999*s)"
    "(220707070707S)(0000000301*s)(230102030405W)(0000000100*s)(240606121212S)(0000086400*s)"
    "(251231235959W)(0000000002*s)";

int main() {
    // --- geen storingen ---
    feed("1-0:99.97.0(0)(0-0:96.7.19)", 128);
    CHECK(powerLogSeen); CHECK_EQ(powerLogCount, 0); CHECK(!powerLogDirty);
    CHECK_EQ(powerLogLatest(), -1);

    // --- andere regel raakt niets ---
    powerLogSeen = false;
    feed("1-0:1.8.1(011916.392*kWh)", 128);
    CHECK(!powerLogSeen); CHECK(!powerLogActive());

    // --- één storing (korte regel) ---
    feed("1-0:99.97.0(1)(0-0:96.7.19)(190214104545W)(0000000456*s)", 128);
    CHECK_EQ(powerLogCount, 1); CHECK(powerLogDirty);
    CHECK_STR(powerLog[0].ts, "190214104545W"); CHECK_EQ(powerLog[0].dur, 456);
    powerLogDirty = false;

    // --- zelfde regel nog eens: niet veranderd ---
    feed("1-0:99.97.0(1)(0-0:96.7.19)(190214104545W)(0000000456*s)", 128);
    CHECK(!powerLogDirty);

    // --- tien storingen, lange regel in stukken van 128 (zoals de firmware) ---
    CHECK(strlen(TEN) > 128);
    feed(TEN, 128);
    CHECK_EQ(powerLogCount, 10); CHECK(powerLogDirty);
    CHECK_STR(powerLog[9].ts, "251231235959W"); CHECK_EQ(powerLog[9].dur, 2);
    CHECK_STR(powerLog[1].ts, "190506091200S"); CHECK_EQ(powerLog[1].dur, 12345);
    CHECK_EQ(powerLogLatest(), 9);
    powerLogDirty = false;

    // --- in kleine stukken (grens midden in een waarde) geeft hetzelfde ---
    feed(TEN, 7);  CHECK(!powerLogDirty); CHECK_EQ(powerLogCount, 10);
    feed(TEN, 1);  CHECK(!powerLogDirty);
    feed(TEN, 13); CHECK(!powerLogDirty); CHECK_EQ(powerLog[4].dur, 240);

    // --- nieuwe storing, oudste valt eraf (aantal blijft 10) ---
    const char *shifted =
        "1-0:99.97.0(10)(0-0:96.7.19)"
        "(190506091200S)(0000012345*s)(200101000130W)(0000000061*s)"
        "(200815143000S)(0000003600*s)(210303101010W)(0000000240*s)(211111111111W)(0000000999*s)"
        "(220707070707S)(0000000301*s)(230102030405W)(0000000100*s)(240606121212S)(0000086400*s)"
        "(251231235959W)(0000000002*s)(270102181941W)(0000000075*s)";
    feed(shifted, 128);
    CHECK(powerLogDirty); CHECK_EQ(powerLogCount, 10);
    CHECK_EQ(powerLogLatest(), 9); CHECK_STR(powerLog[9].ts, "270102181941W");
    powerLogDirty = false;

    // --- volgorde niet chronologisch: meest recente wordt toch gevonden ---
    feed("1-0:99.97.0(3)(0-0:96.7.19)(240606121212S)(0000000010*s)(261230102221W)(0000000020*s)(190214104545W)(0000000030*s)", 128);
    CHECK_EQ(powerLogCount, 3); CHECK_EQ(powerLogLatest(), 1);
    CHECK_EQ(powerLog[3].ts[0], 0);                               // rest gewist

    // --- minder storingen (meter gereset): ook een wijziging ---
    powerLogDirty = false;
    feed("1-0:99.97.0(0)(0-0:96.7.19)", 128);
    CHECK(powerLogDirty); CHECK_EQ(powerLogCount, 0);

    // --- kapotte regel: niets veranderen ---
    powerLogDirty = false;
    feed("1-0:99.97.0", 128);
    CHECK(!powerLogDirty);

    // --- meer dan 10 paren: niet buiten de lijst schrijven ---
    std::string big = "1-0:99.97.0(12)(0-0:96.7.19)";
    for (int i = 0; i < 12; i++) { char e[40]; snprintf(e, sizeof(e), "(2501%02d120000W)(%010d*s)", i + 1, i); big += e; }
    feed(big.c_str(), 128);
    CHECK_EQ(powerLogCount, 10); CHECK_STR(powerLog[9].ts, "250110120000W");

    // --- ISO tijd voor Home Assistant ---
    char iso[28];
    CHECK(meterTimeIso("270102181941W", iso, sizeof(iso))); CHECK_STR(iso, "2027-01-02T18:19:41+01:00");
    CHECK(meterTimeIso("260712093000S", iso, sizeof(iso))); CHECK_STR(iso, "2026-07-12T09:30:00+02:00");
    CHECK(meterTimeIso("260712093000", iso, sizeof(iso)));  CHECK_STR(iso, "2026-07-12T09:30:00");
    CHECK(!meterTimeIso("2607", iso, sizeof(iso)));
    CHECK(!meterTimeIso("26071209300xW", iso, sizeof(iso)));

    return finish("test_powerlog");
}
