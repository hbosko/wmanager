#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <ESP8266httpUpdate.h>
  #define FW_BOARD_TYPE_STR "esp8266"

  #define ESP_REBOOT ESP.restart()
#elif defined(ESP32)
  #include <WiFi.h>
  #include <HTTPClient.h>
  #include <HTTPUpdate.h>
  #define FW_BOARD_TYPE_STR "esp32"
  #define ESP_REBOOT ESP.restart()
  #ifndef FORMAT_LITTLEFS_IF_FAILED
    #define FORMAT_LITTLEFS_IF_FAILED true
  #endif
  #ifndef LED_BUILTIN
    #define LED_BUILTIN 8
  #endif
#endif

#ifdef ENABLE_OTA
  #include <ArduinoOTA.h>
#endif

// ESPAsyncWebServer (the Aircoookie fork, or the maintained 2.4.x release).
#include "ESPAsyncWebServer.h"

#include <DNSServer.h>
#include "src/ESPAsyncHTTPUpdateServer/ESPAsyncHTTPUpdateServer.h"

#ifdef ENABLE_FS_Editor
  #include "src/SPIFFSEditor_MOD/SPIFFSEditor_MOD.h"
#endif

#ifdef ENABLE_MDNS
  #if defined(ESP8266)
    #include <ESP8266mDNS.h>
  #else
    #include <ESPmDNS.h>
  #endif
#endif

#include "src/AsyncMqttClient/AsyncMqttClient.h"

#ifdef ENABLE_UDP
  #include <WiFiUdp.h>
#endif

#include <Wire.h>
