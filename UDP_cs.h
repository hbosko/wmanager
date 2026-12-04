#pragma once

#ifdef ENABLE_UDP

constexpr uint16_t UDP_LOCAL_PORT     = 4210;   // we listen here
constexpr uint16_t UDP_DEFAULT_PORT   = 4211;   // peers / beacon destination
constexpr uint32_t UDP_BEACON_MS      = 60000;
// 640 = the largest relayed frame: a 512 B WebSocket payload plus "<sub_type>|".
constexpr size_t   UDP_MAX_PACKET     = 640;

// Rate limit for frames relayed from a websocket/MQTT client to the group.
constexpr uint32_t UDP_RELAY_MIN_MS   = 10;

enum UdpMode : uint8_t {
  UDP_MODE_OFF        = 0,
  UDP_MODE_LISTEN     = 1,   // slave
  UDP_MODE_BROADCAST  = 2    // master
};

struct DiscoveredDevice {
  char     ip[16];
  char     type[64];
  uint32_t lastSeen;
};

#ifndef MAX_DISCOVERED_DEVICES
  #define MAX_DISCOVERED_DEVICES 10
#endif

struct UdpSettings_t {
  bool udpMaster   = false;
  bool udpReciever = false;
};

extern UdpSettings_t UdpSettings;

// ---- state ----------------------------------------------------------------
WiFiUDP   udp;
uint16_t  udpPort         = UDP_DEFAULT_PORT;
uint8_t   Udp_mode        = UDP_MODE_LISTEN;   // 0 off, 1 listen, 2 broadcast
uint8_t   udp_connected   = 0;
uint32_t  udp_last_beacon = 0;
volatile bool udp_rebind_req = false;             // set by HTTP handlers, applied in loop()
uint32_t  udp_last_send   = 0;                 // rate limit for relayed frames
IPAddress udp_last_ip((uint32_t)0);
char      udp_rx[UDP_MAX_PACKET];

#include "UDP_indexHTML.h"

#endif 