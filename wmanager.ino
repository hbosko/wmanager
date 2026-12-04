// ---- feature switches (0 = off) --------------------------------------------
#define ENABLE_DEBUG_service        1
#define ENABLE_webSockets_service   1
#define ENABLE_MQTT_service         1
#define ENABLE_OTA_service          0
#define ENABLE_MDNS_service         1
#define ENABLE_UDP_service          1
#define ENABLE_FS_Editor_service    1
#define FIRMWARE_UPDATE_service     0
#define PASSWD_PROTECTED_service    0
#define ENABLE_BLINK_service        1

// 1 = index page from PROGMEM (index_HTML.h), 0 = index.html(.gz) from LittleFS
#define include_indexHTML           1

#include "define.h"
#include "ESP_settings.h"
#include "library.h"
#include "enum_stuff.h"
#include "helpers.h"
#ifdef ENABLE_UDP
  #include "UDP_cs.h"
#endif
#include "library_state.h"

#if include_indexHTML == 1
  #include "index_HTML.h"
#endif

#include "prototype.h"

#include "SVC_MQTT.h"
#include "SVC_FS_editor.h"
#include "SVC_OTA.h"
#include "SVC_Scanner.h"
#include "MOD_esp_pin.h"
#include "WManagerCustom.h"


// =============================================================================
void setup() {
  #ifdef ENABLE_DEBUG
    Serial.begin(115200);
    delay(50);
    DEBUG_PRINTLN();
    DEBUG_PRINTF_P("Wmanager %s (%s)\n", FIRMWARE_VERSION, FW_BOARD_TYPE_STR);
  #endif

  init_ChipID();
  initCleanBoardName();

  #if defined(ESP8266)
    if (!LittleFS.begin()) {
      DEBUG_PRINTLN(F("LittleFS mount failed"));
    } else {
      DEBUG_PRINTLN(F("LittleFS mounted"));
    }
  #else
    if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
      DEBUG_PRINTLN(F("LittleFS mount failed - continuing without a filesystem"));
    } else {
      DEBUG_PRINTLN(F("LittleFS mounted"));
    }
  #endif

  init_esp_settings();
  initWMConfigDefaults();

  init_global_login();

  #ifdef ENABLE_UDP
    udp_load_settings();
  #endif

  init_CUSTOM_WIFI();

  init_firmwareUpdater();
  WIFIMANAGER_server_path();
  init_WEB_server();

  #ifdef ENABLE_FS_Editor
    init_FS_editor();
  #endif

  #ifdef ENABLE_webSockets
    init_webSockets();
  #endif

  server.begin();
  DEBUG_PRINTLN(F("WEB server started."));

  #ifdef ENABLE_UDP
    udp_cs_init();
  #endif

  #ifdef ENABLE_BLINK
    init_ESP_PIN();
  #endif

  #ifdef ENABLE_MQTT
    init_MQTT_async();
  #endif

  #ifdef FIRMWARE_UPDATE
    httpUpdate_init();
  #endif

  DEBUG_PRINTF_P("Ready, heap: %u B\n", (unsigned)ESP.getFreeHeap());
}

// =============================================================================
void loop() {
  loop_CUSTOM_WIFI();

  #ifdef ENABLE_webSockets
    static uint32_t ws_cleanup_at = 0;
    if (millis() - ws_cleanup_at >= 1000) {
      ws_cleanup_at = millis();
      ws.cleanupClients(WS_MAX_CLIENTS);
    }
  #endif

  #ifdef ENABLE_MQTT
    MQTT_LOOP();
  #endif

  const unsigned long currentMillis = millis();

  if (currentMillis - loop_time_1h >= interval_1h) {
    loop_time_1h = currentMillis;
    #ifdef PASSWD_PROTECTED
      tokenTimeOut();
    #endif
  }

  if (currentMillis - loop_time_30s >= interval_30s) {
    loop_time_30s = currentMillis;
    #ifdef ENABLE_MQTT
      mqtt_publish_info(mqtt_ESPinfo);
    #endif

    #ifdef ENABLE_webSockets
      if (!apActive && ws.count() > 0) ws.textAll(F("espinfo"));
    #endif
  }

  #ifdef FIRMWARE_UPDATE
    httpUpdate_loop();
  #endif

  #ifdef ENABLE_UDP
    handleUdpSync_loop();
  #endif

  services_poll();

  #ifdef ENABLE_BLINK
    wifiConnectingLedStatus();
    run_ESP_Blink();
  #endif

  client_state();
  heap_guard();
  esp_reboot_timer();

  delay(1);
}
