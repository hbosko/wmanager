#pragma once

#ifndef ENABLE_DEBUG_service
  #define ENABLE_DEBUG_service       0
#endif
#ifndef ENABLE_webSockets_service
  #define ENABLE_webSockets_service  1
#endif
#ifndef ENABLE_MQTT_service
  #define ENABLE_MQTT_service        1
#endif
#ifndef ENABLE_OTA_service
  #define ENABLE_OTA_service         0
#endif
#ifndef ENABLE_MDNS_service
  #define ENABLE_MDNS_service        1
#endif
#ifndef ENABLE_UDP_service
  #define ENABLE_UDP_service         1
#endif
#ifndef ENABLE_FS_Editor_service
  #define ENABLE_FS_Editor_service   1
#endif
#ifndef FIRMWARE_UPDATE_service
  #define FIRMWARE_UPDATE_service    0
#endif
#ifndef PASSWD_PROTECTED_service
  #define PASSWD_PROTECTED_service   0
#endif
#ifndef ENABLE_BLINK_service
  #define ENABLE_BLINK_service       0
#endif
#ifndef include_indexHTML
  #define include_indexHTML          0
#endif

static_assert(ENABLE_DEBUG_service      == 0 || ENABLE_DEBUG_service      == 1, "ENABLE_DEBUG_service must be 0/1");
static_assert(ENABLE_webSockets_service == 0 || ENABLE_webSockets_service == 1, "ENABLE_webSockets_service must be 0/1");
static_assert(ENABLE_MQTT_service       == 0 || ENABLE_MQTT_service       == 1, "ENABLE_MQTT_service must be 0/1");
static_assert(ENABLE_OTA_service        == 0 || ENABLE_OTA_service        == 1, "ENABLE_OTA_service must be 0/1");
static_assert(ENABLE_MDNS_service       == 0 || ENABLE_MDNS_service       == 1, "ENABLE_MDNS_service must be 0/1");
static_assert(ENABLE_UDP_service        == 0 || ENABLE_UDP_service        == 1, "ENABLE_UDP_service must be 0/1");
static_assert(ENABLE_FS_Editor_service  == 0 || ENABLE_FS_Editor_service  == 1, "ENABLE_FS_Editor_service must be 0/1");
static_assert(FIRMWARE_UPDATE_service   == 0 || FIRMWARE_UPDATE_service   == 1, "FIRMWARE_UPDATE_service must be 0/1");
static_assert(PASSWD_PROTECTED_service  == 0 || PASSWD_PROTECTED_service  == 1, "PASSWD_PROTECTED_service must be 0/1");
static_assert(ENABLE_BLINK_service      == 0 || ENABLE_BLINK_service      == 1, "ENABLE_BLINK_service must be 0/1");
static_assert(include_indexHTML         == 0 || include_indexHTML         == 1, "include_indexHTML must be 0/1");

#if ENABLE_DEBUG_service == 1
  #define ENABLE_DEBUG
#endif
#if PASSWD_PROTECTED_service == 1
  #define PASSWD_PROTECTED
#endif
#if ENABLE_OTA_service == 1
  #define ENABLE_OTA
#endif
#if ENABLE_webSockets_service == 1
  #define ENABLE_webSockets
#endif
#if FIRMWARE_UPDATE_service == 1
  #define FIRMWARE_UPDATE
#endif
#if ENABLE_MQTT_service == 1
  #define ENABLE_MQTT
#endif
#if ENABLE_MDNS_service == 1
  #define ENABLE_MDNS
#endif
#if ENABLE_FS_Editor_service == 1
  #define ENABLE_FS_Editor
#endif
#if ENABLE_BLINK_service == 1
  #define ENABLE_BLINK
#endif
#if ENABLE_UDP_service == 1
  #define ENABLE_UDP
#endif


#ifdef ENABLE_DEBUG
  #define DEBUG_PRINT(x)           Serial.print(x)
  #define DEBUG_PRINTDEC(x)        Serial.print(x, DEC)
  #define DEBUG_PRINTLN(x)         Serial.println(x)
  #define DEBUG_PRINTF(fmt, ...)   Serial.printf(fmt, ##__VA_ARGS__)
  #define DEBUG_PRINTF_P(fmt, ...) Serial.printf(fmt, ##__VA_ARGS__)
  #define DEBUG_FLUSH()            Serial.flush()
#else
  #define DEBUG_PRINT(x)           do {} while (0)
  #define DEBUG_PRINTDEC(x)        do {} while (0)
  #define DEBUG_PRINTLN(x)         do {} while (0)
  #define DEBUG_PRINTF(fmt, ...)   do {} while (0)
  #define DEBUG_PRINTF_P(fmt, ...) do {} while (0)
  #define DEBUG_FLUSH()            do {} while (0)
#endif

#ifndef ARRAY_SIZE
  #define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif
