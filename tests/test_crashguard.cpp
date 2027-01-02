// Tests voor de crash bewaking (ESP8266 variant): crash-reeks, veilige modus, herstart, stabiel.
#include "stubs.h"
#define ESP8266 1
uint32_t g_rtc[64];     // nagebootst RTC geheugen
struct rst_info { uint32_t reason, exccause, epc1, epc2, epc3, excvaddr, depc; };
enum { REASON_DEFAULT_RST = 0, REASON_WDT_RST = 1, REASON_EXCEPTION_RST = 2, REASON_SOFT_WDT_RST = 3, REASON_SOFT_RESTART = 4 };
static rst_info g_cur;
struct Print {
    void print(const char *s) { fputs(s, stdout); } void print(const String &s) { fputs(s.c_str(), stdout); }
    void print(char c) { putchar(c); }
    template <class... A> void printf_P(const char *f, A... a) { printf(f, a...); }
};
struct { rst_info *getResetInfoPtr() { return &g_cur; } uint32_t getFreeHeap() { return 30000; } } ESP;
static String resetReasonText() { return String("Software/System restart"); }
char DSRMTIMESTAMP[20] = "261108120000W";

//@@GENERATED@@

static void boot(uint32_t reason) { g_cur = {reason, 28, 0x40212345, 0, 0, 4, 0}; crashguardBoot(); }
static void crash() {
    rst_info r = {REASON_EXCEPTION_RST, 28, 0x40212345, 0, 0, 4, 0};
    uint32_t stk[6] = {1, 0x40212345, 5, 0x4021abcd, 0x3ffe0000, 0x40100123};
    cachedUptimeSec = 47;
    custom_crash_callback(&r, (uintptr_t)stk, (uintptr_t)(stk + 6));
}

int main() {
    printf("test_crashguard\n");
    memset(g_rtc, 0xA5, sizeof(g_rtc));                 // rommel na stroom aan
    boot(REASON_DEFAULT_RST);
    CHECK(!safeMode); CHECK(!crashedThisBoot); CHECK_EQ(bootState.crashCount, 0);

    crash(); boot(REASON_EXCEPTION_RST);
    CHECK(crashedThisBoot); CHECK_EQ(bootState.crashCount, 1); CHECK(!safeMode);
    CHECK_EQ(bootState.exccause, 28); CHECK_EQ(bootState.uptimeSec, 47);
    CHECK_EQ(bootState.addrs[0], 0x40212345u); CHECK_EQ(bootState.addrs[1], 0x4021abcdu); CHECK_EQ(bootState.addrs[2], 0x40100123u);
    CHECK_STR(bootState.meterTime, "261108120000W");

    crash(); boot(REASON_EXCEPTION_RST);
    CHECK_EQ(bootState.crashCount, 2); CHECK(!safeMode);

    boot(REASON_WDT_RST);                                // hardware watchdog: geen callback
    CHECK_EQ(bootState.crashCount, 3); CHECK(safeMode);  // 3 crashes → veilige modus

    boot(REASON_SOFT_RESTART);                           // /restart
    CHECK(!safeMode); CHECK_EQ(bootState.crashCount, 0);
    CHECK(bootState.hasCrash);                           // laatste crash blijft zichtbaar

    crash(); boot(REASON_EXCEPTION_RST);
    CHECK_EQ(bootState.crashCount, 1);
    g_millis = STABLE_AFTER_MS + 1; crashguardLoop(130); // 2 min stabiel → teller op 0
    boot(REASON_SOFT_RESTART);
    CHECK_EQ(bootState.crashCount, 0);

    crashguardForceSafeNextBoot(); boot(REASON_SOFT_RESTART);
    CHECK(safeMode);                                     // /restart?safe=1
    boot(REASON_SOFT_RESTART);
    CHECK(!safeMode);

    return finish("test_crashguard");
}
