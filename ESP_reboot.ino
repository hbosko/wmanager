
void esp_reboot_timer() {
  if (!esp_reboot) return;

  static uint32_t reboot_at = 0;
  if (reboot_at == 0) {
    reboot_at = millis() + 1500;
    DEBUG_PRINTLN(F("Reboot requested, waiting for the response"));
    return;
  }
  if ((int32_t)(millis() - reboot_at) >= 0) {
    DEBUG_PRINTLN(F("Rebooting"));
    DEBUG_FLUSH();
    ESP_REBOOT;
  }
}


#ifndef HEAP_GUARD_ENABLED
  #define HEAP_GUARD_ENABLED 1
#endif
#if defined(ESP8266)
  constexpr uint32_t HEAP_GUARD_MIN_FREE  = 5000;
  constexpr uint32_t HEAP_GUARD_MIN_BLOCK = 2500;
#else
  constexpr uint32_t HEAP_GUARD_MIN_FREE  = 20000;
  constexpr uint32_t HEAP_GUARD_MIN_BLOCK = 8000;
#endif
constexpr uint32_t HEAP_GUARD_PERIOD_MS = 5000;
constexpr uint32_t HEAP_GUARD_ARM_MS    = 60000;
constexpr uint8_t  HEAP_GUARD_STRIKES   = 3;

void heap_guard() {
  #if HEAP_GUARD_ENABLED
    static uint32_t next_check = 0;
    static uint8_t  strikes    = 0;

    const uint32_t now = millis();
    if (now < HEAP_GUARD_ARM_MS || esp_reboot) return;
    if ((int32_t)(now - next_check) < 0) return;
    next_check = now + HEAP_GUARD_PERIOD_MS;

    const uint32_t free_heap = ESP.getFreeHeap();
    #if defined(ESP8266)
      const uint32_t max_block = ESP.getMaxFreeBlockSize();
    #else
      const uint32_t max_block = ESP.getMaxAllocHeap();
    #endif

    if (free_heap < HEAP_GUARD_MIN_FREE || max_block < HEAP_GUARD_MIN_BLOCK) {
      if (++strikes >= HEAP_GUARD_STRIKES) {
        DEBUG_PRINTF_P("heap guard: free %u, block %u - restarting\n",
                       (unsigned)free_heap, (unsigned)max_block);
        esp_reboot = true;
      }
    } else {
      strikes = 0;
    }
  #endif
}
