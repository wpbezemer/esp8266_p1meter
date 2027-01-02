#pragma once
// **********************************
// * Platform: ESP8266 of ESP32-C3  *
// **********************************
// Alles wat per chip verschilt staat hier, zodat de rest van de firmware gedeeld is.
// Ondersteund: ESP8266 (Wemos D1 mini, NodeMCU) en ESP32-C3 (LOLIN C3 mini).

#if defined(ESP8266)

  #define P1_PLATFORM   "esp8266"
  #define P1_CHIP_NAME  "ESP8266"
  // P1 data op de hardware UART RX pin (GPIO3), signaal geïnverteerd via het UART register
  #define P1Serial      Serial
  #define WIFI_OPEN_AUTH ENC_TYPE_NONE

  inline uint32_t chipId()          { return ESP.getChipId(); }
  inline uint32_t flashRealSize()   { return ESP.getFlashChipRealSize(); }
  inline uint32_t flashBuildSize()  { return ESP.getFlashChipSize(); }
  inline uint32_t maxFreeBlock()    { return ESP.getMaxFreeBlockSize(); }
  inline uint8_t  heapFragment()    { return ESP.getHeapFragmentation(); }
  inline String   coreVersion()     { return ESP.getCoreVersion(); }
  inline String   resetReasonText() { return ESP.getResetReason(); }
  inline size_t   fsTotal()         { FSInfo i; return LittleFS.info(i) ? i.totalBytes : 0; }
  inline size_t   fsUsed()          { FSInfo i; return LittleFS.info(i) ? i.usedBytes : 0; }
  inline bool     fsBegin()         { return LittleFS.begin(); }   // formatteert zelf bij een leeg FS

#elif defined(ESP32)

  #include <esp_system.h>
  #include <sdkconfig.h>
  #include <esp_arduino_version.h>

  #define P1_PLATFORM   CONFIG_IDF_TARGET          // "esp32c3"
  #define P1_CHIP_NAME  "ESP32-C3"
  // P1 data op een eigen UART (Serial1) met inversie in hardware; USB blijft vrij voor
  // flashen en debug. Pin: zie P1_RX_PIN in variables.h.
  #define P1Serial      Serial1
  #define WIFI_OPEN_AUTH WIFI_AUTH_OPEN

  // ESP32 Print kent geen printf_P; PSTR is daar een gewone string
  #ifndef printf_P
    #define printf_P printf
  #endif

  inline uint32_t chipId()          { return (uint32_t)(ESP.getEfuseMac() >> 24) & 0xFFFFFF; }
  inline uint32_t flashRealSize()   { return ESP.getFlashChipSize(); }
  inline uint32_t flashBuildSize()  { return ESP.getFlashChipSize(); }
  inline uint32_t maxFreeBlock()    { return ESP.getMaxAllocHeap(); }
  inline uint8_t  heapFragment()    {
      uint32_t f = ESP.getFreeHeap();
      return f ? (uint8_t)(100 - (uint64_t)ESP.getMaxAllocHeap() * 100 / f) : 0;
  }
  inline String   coreVersion()     {
      return String(ESP_ARDUINO_VERSION_MAJOR) + "." + ESP_ARDUINO_VERSION_MINOR + "." + ESP_ARDUINO_VERSION_PATCH;
  }
  inline String   resetReasonText() {
      switch (esp_reset_reason()) {
          case ESP_RST_POWERON:  return F("Power On");
          case ESP_RST_EXT:      return F("External Reset");
          case ESP_RST_SW:       return F("Software/System restart");
          case ESP_RST_PANIC:    return F("Panic / exception");
          case ESP_RST_INT_WDT:  return F("Interrupt watchdog");
          case ESP_RST_TASK_WDT: return F("Task watchdog");
          case ESP_RST_WDT:      return F("Watchdog");
          case ESP_RST_DEEPSLEEP:return F("Deep sleep");
          case ESP_RST_BROWNOUT: return F("Brownout (voedingsspanning te laag)");
          default:               return String(F("Reset ")) + (int)esp_reset_reason();
      }
  }
  inline size_t   fsTotal()         { return LittleFS.totalBytes(); }
  inline size_t   fsUsed()          { return LittleFS.usedBytes(); }
  inline bool     fsBegin()         { return LittleFS.begin(true); }  // true = formatteren bij fout

#else
  #error "Alleen ESP8266 en ESP32 (C3) worden ondersteund"
#endif
