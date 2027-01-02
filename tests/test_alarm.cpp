// Tests voor de waarschuwingen: overbelasting per fase en capaciteitstarief (alarm.h)
#include "stubs.h"

//@@GENERATED@@

int main() {
    // --- stroom per fase ---
    CHECK_EQ(phaseMilliAmps(8000, 1792, 0, 221000), 8108);      // 1792 W / 221 V = 8,1 A (meter zegt 8 A)
    CHECK_EQ(phaseMilliAmps(10000, 2267, 0, 221000), 10257);
    CHECK_EQ(phaseMilliAmps(3000, 0, 460, 230000), 3000);       // teruglevering 2 A, meter zegt 3 A: hoogste
    CHECK_EQ(phaseMilliAmps(0, 0, 690, 230000), 3000);          // teruglevering telt ook
    CHECK_EQ(phaseMilliAmps(5000, 1000, 0, 0), 5000);           // geen spanning: wat de meter meldt
    CHECK_EQ(phaseMilliAmps(0, 17250, 0, 230000), 75000);       // groot vermogen: geen overloop

    // --- aan pas na 10 s boven de grens ---
    AlarmState a = {};
    unsigned long t = 0;
    CHECK(!alarmStep(a, true, false, t, "270102170000W"));     // t = 0 mag ook
    t += 5000;  CHECK(!alarmStep(a, true, false, t, "270102170005W"));
    t += 4000;  CHECK(!alarmStep(a, true, false, t, "270102170009W"));
    CHECK(!a.active);
    t += 1100;  CHECK(alarmStep(a, true, false, t, "270102170010W"));
    CHECK(a.active); CHECK_EQ(a.count, 1u); CHECK_STR(a.lastTs, "270102170010W");

    // --- korte piek telt niet ---
    AlarmState b = {};
    t = 100000;
    CHECK(!alarmStep(b, true, false, t, "x"));
    t += 8000;  CHECK(!alarmStep(b, false, false, t, "x"));    // onderbroken
    t += 3000;  CHECK(!alarmStep(b, true, false, t, "x"));     // opnieuw beginnen
    t += 9000;  CHECK(!alarmStep(b, true, false, t, "x"));
    CHECK(!b.active);
    t += 1500;  CHECK(alarmStep(b, true, false, t, "x"));
    CHECK(b.active);

    // --- uit pas na 30 s onder de herstelgrens ---
    t += 1000;  CHECK(!alarmStep(a, false, true, t, "y"));
    t += 20000; CHECK(!alarmStep(a, false, true, t, "y"));
    t += 5000;  CHECK(!alarmStep(a, false, false, t, "y"));    // tussen grens en herstelgrens: blijft aan
    CHECK(a.active);
    t += 1000;  CHECK(!alarmStep(a, false, true, t, "y"));
    t += 29000; CHECK(!alarmStep(a, false, true, t, "y"));
    t += 1500;  CHECK(alarmStep(a, false, true, t, "y"));
    CHECK(!a.active); CHECK_EQ(a.count, 1u); CHECK_STR(a.lastTs, "270102170010W");

    // --- tweede keer ---
    t += 1000;  alarmStep(a, true, false, t, "z1");
    t += 10000; CHECK(alarmStep(a, true, false, t, "z2"));
    CHECK_EQ(a.count, 2u); CHECK_STR(a.lastTs, "z2");

    // --- grens uitgezet ---
    CHECK(alarmDisable(a)); CHECK(!a.active);
    CHECK(!alarmDisable(a));

    // --- millis() loopt over (na 49 dagen) ---
    AlarmState w = {};
    t = 0xFFFFFFFFUL - 3000;
    CHECK(!alarmStep(w, true, false, t, "w"));
    t += 11000;                                                  // over nul heen
    CHECK(alarmStep(w, true, false, t, "w"));

    // --- overbelasting met echte waarden: grens 8 A, L2 op 8,1 A ---
    const long lim = 8 * 1000L;
    const long l2 = phaseMilliAmps(8000, 1792, 0, 221000);
    CHECK(l2 >= lim);
    CHECK(!(l2 < lim - 1000L));                                  // niet onder de herstelgrens (7 A)

    return finish("test_alarm");
}
