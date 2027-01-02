// Minimale Arduino/ESP nabootsing om firmware-functies op de computer te testen.
#pragma once
#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <string>

#define DEBUG 0
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#define DEBUG_PRINTF(...)
#define F(x) x
#define PSTR(x) x
#define PROGMEM

// --- test helpers ---
static int g_fails = 0, g_checks = 0;
#define CHECK(c) do { g_checks++; if (!(c)) { printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); g_fails++; } } while (0)
#define CHECK_EQ(a, b) do { g_checks++; long long _a = (long long)(a), _b = (long long)(b); \
    if (_a != _b) { printf("  FAIL %s:%d: %s == %s (%lld != %lld)\n", __FILE__, __LINE__, #a, #b, _a, _b); g_fails++; } } while (0)
#define CHECK_STR(a, b) do { g_checks++; if (strcmp((a), (b)) != 0) { \
    printf("  FAIL %s:%d: %s == \"%s\" (was \"%s\")\n", __FILE__, __LINE__, #a, (b), (a)); g_fails++; } } while (0)
static int finish(const char *name) {
    printf("%s: %d controles, %d fout\n", name, g_checks, g_fails);
    return g_fails ? 1 : 0;
}

// --- Arduino String (genoeg voor de geteste code) ---
struct String : std::string {
    String(const char *s = "") : std::string(s ? s : "") {}
    String(const std::string &s) : std::string(s) {}
    String operator+(const char *o) const { return String(std::string(*this) + o); }
    String operator+(const String &o) const { return String(std::string(*this) + std::string(o)); }
    String operator+(unsigned long v) const { return String(std::string(*this) + std::to_string(v)); }
    size_t length() const { return size(); }
    const char *c_str() const { return std::string::c_str(); }
};

// --- tijd ---
static unsigned long g_millis = 0;
static unsigned long millis() { return g_millis; }
static void yield() {}
