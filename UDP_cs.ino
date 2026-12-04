// UDP discovery / sync service.
//
// Protocol (one datagram = one request, the reply goes to the sender):
//   "WM?"                  -> "WM!<name>,<board>,<fw>,<ip>,<port>,<mode>"
//   "WM:GET"               -> same as "WM?"
//   "WM:MODE=<0|1|2>"      -> "WM:OK"     0 off, 1 listen (slave), 2 broadcast (master)
//   "WM:INFO"              -> the /esp/info JSON (one datagram)
//   "PING|<type>"          -> "PONG|<type>|<sub_type>|<master|slave|standalone>"
//                             only answered when <type> is our own type
//   "<sub_type>|<frame>"   -> applied only in LISTEN mode

#ifdef ENABLE_UDP

DiscoveredDevice discoveredDevices[MAX_DISCOVERED_DEVICES];
int      discoveredDeviceCount = 0;
UdpSettings_t UdpSettings;

const char* udp_mode_str() {
  switch (Udp_mode) {
    case UDP_MODE_OFF:       return "off";
    case UDP_MODE_LISTEN:    return "listen";
    case UDP_MODE_BROADCAST: return "broadcast";
    default:                 return "?";
  }
}

uint16_t udp_get_port()     { return udpPort; }
uint8_t  udp_get_mode()     { return Udp_mode; }
bool     udp_is_connected() { return udp_connected != 0; }

// ---- socket -------
static void udp_bind() {
  udp.stop();
  if (Udp_mode == UDP_MODE_OFF) {
    udp_connected = 0;
    return;
  }
  if (!udp.begin(UDP_LOCAL_PORT)) {
    DEBUG_PRINTF_P("UDP bind %u failed\n", (unsigned)UDP_LOCAL_PORT);
    udp_connected = 0;
    return;
  }
  udp_connected   = 1;
  udp_last_ip     = WiFi.localIP();
  udp_last_beacon = millis();
  DEBUG_PRINTF_P("UDP listening on %u\n", (unsigned)UDP_LOCAL_PORT);
}

void udp_cs_init() {
  udp_last_ip = WiFi.localIP();
  udp_bind();
}

void udp_set_mode(uint8_t mode) {
  if (mode > UDP_MODE_BROADCAST) mode = UDP_MODE_OFF;
  Udp_mode = mode;

  UdpSettings.udpMaster   = (Udp_mode == UDP_MODE_BROADCAST);
  UdpSettings.udpReciever = (Udp_mode == UDP_MODE_LISTEN);

  udp_last_beacon = millis(); 
  udp_rebind_req  = true;
}

// ---- packets ----
static size_t udp_build_identity(char* out, size_t out_len) {
  char ipbuf[16];
  ip_to_cstr(WiFi.localIP(), ipbuf, sizeof(ipbuf));
  const int n = snprintf(out, out_len, "WM!%s,%s,%s,%s,%u,%s",
                         device_name, clean_board_name, FIRMWARE_VERSION, ipbuf,
                         (unsigned)udpPort, udp_mode_str());
  return (n > 0 && (size_t)n < out_len) ? (size_t)n : 0;
}

static void udp_reply(const IPAddress& to, uint16_t to_port, const char* data, size_t len) {
  if (data == nullptr || len == 0) return;
  udp.beginPacket(to, to_port);
  udp.write((const uint8_t*)data, len);
  udp.endPacket();
}

// Broadcasts "PING|<type>" so devices of the same type answer with PONG.
void discoverSameModules() {
  char pingMsg[64];
  const int n = snprintf(pingMsg, sizeof(pingMsg), "PING|%s", MODULE_TYPE(conf_type));
  if (n <= 0 || (size_t)n >= sizeof(pingMsg)) return;
  udp_reply(IPAddress(255, 255, 255, 255), UDP_LOCAL_PORT, pingMsg, (size_t)n);
}

void addDeviceToList(const char* ip, const char* typeData) {
  if (ip == nullptr || typeData == nullptr) return;

  for (int i = 0; i < discoveredDeviceCount; i++) {
    if (strcmp(discoveredDevices[i].ip, ip) == 0) {
      discoveredDevices[i].lastSeen = millis();
      copy_cstr(discoveredDevices[i].type, sizeof(discoveredDevices[i].type), typeData);
      return;
    }
  }
  if (discoveredDeviceCount >= MAX_DISCOVERED_DEVICES) return;

  DiscoveredDevice& d = discoveredDevices[discoveredDeviceCount];
  copy_cstr(d.ip, sizeof(d.ip), ip);
  copy_cstr(d.type, sizeof(d.type), typeData);
  d.lastSeen = millis();
  discoveredDeviceCount++;
}

// Master -> every discovered device of our own type/sub type.
void sendUdpUnicastToGroup(const char* payload, size_t len) {
  if (Udp_mode != UDP_MODE_BROADCAST) return;
  if (payload == nullptr || len == 0) return;

  const char* localSubType = MODULE_sub_TYPE(conf_sub_type);
  const char* localType    = MODULE_TYPE(conf_type);

  // "<type>|<sub_type>|" matched as a prefix of "<type>|<sub_type>|<mode>"
  char targetMatchString[64];
  const int n = snprintf(targetMatchString, sizeof(targetMatchString), "%s|%s|", localType, localSubType);
  if (n <= 0 || (size_t)n >= sizeof(targetMatchString)) return;
  const size_t matchLen = (size_t)n;

  // "<sub_type>|<frame>" - the receiver splits at the first '|'.
  char syncPayload[600];
  const int m = snprintf(syncPayload, sizeof(syncPayload), "%s|%s", localSubType, payload);
  if (m <= 0 || (size_t)m >= sizeof(syncPayload)) return;

  for (int i = 0; i < discoveredDeviceCount; i++) {
    yield();
    if (strncmp(discoveredDevices[i].type, targetMatchString, matchLen) != 0) continue;

    IPAddress targetIP;
    if (targetIP.fromString(discoveredDevices[i].ip)) {
      udp_reply(targetIP, UDP_LOCAL_PORT, syncPayload, (size_t)m);
    }
  }
  udp_last_send = millis(); 
}

void udp_handle_packet(const char* packet, size_t len,
                       const IPAddress& from, uint16_t from_port) {
  if (packet == nullptr || len == 0) return;

  if (strncmp(packet, "WM?", 3) == 0 || strncmp(packet, "WM:GET", 6) == 0) {
    char out[160];
    const size_t n = udp_build_identity(out, sizeof(out));
    udp_reply(from, from_port, out, n);
    return;
  }

  if (strncmp(packet, "WM:MODE=", 8) == 0) {
    udp_set_mode((uint8_t)atoi(packet + 8));
    udp_reply(from, from_port, "WM:OK", 5);
    return;
  }

  if (strncmp(packet, "WM:INFO", 7) == 0) {
    const size_t n = ESPinfo_json(json_scratch, sizeof(json_scratch));
    udp_reply(from, from_port, json_scratch, n);
    return;
  }

  if (strncmp(packet, "PING|", 5) == 0) {
    const char* searchedType = packet + 5;
    if (strcmp(searchedType, MODULE_TYPE(conf_type)) != 0) return;

    const char* myMode = (Udp_mode == UDP_MODE_BROADCAST) ? "master"
                       : (Udp_mode == UDP_MODE_LISTEN)    ? "slave"
                                                          : "standalone";
    char pongMsg[96];
    const int n = snprintf(pongMsg, sizeof(pongMsg), "PONG|%s|%s|%s",
                           MODULE_TYPE(conf_type), MODULE_sub_TYPE(conf_sub_type), myMode);
    if (n > 0 && (size_t)n < sizeof(pongMsg)) {
      udp_reply(from, from_port, pongMsg, (size_t)n);
    }
    return;
  }

  if (strncmp(packet, "PONG|", 5) == 0) {
    char ipbuf[16];
    ip_to_cstr(from, ipbuf, sizeof(ipbuf));
    addDeviceToList(ipbuf, packet + 5);
    return;
  }

  // "<sub_type>|<frame>" - only a listener applies it.
  if (Udp_mode == UDP_MODE_LISTEN) {
    const char* pipeChar = strchr(packet, '|');
    if (pipeChar == nullptr) return;

    char receivedSubType[33];
    size_t subTypeLen = (size_t)(pipeChar - packet);
    if (subTypeLen >= sizeof(receivedSubType)) subTypeLen = sizeof(receivedSubType) - 1;
    memcpy(receivedSubType, packet, subTypeLen);
    receivedSubType[subTypeLen] = '\0';

    if (strcmp(receivedSubType, MODULE_sub_TYPE(conf_sub_type)) != 0) return;

    const char* actualPayload = pipeChar + 1;
    const bool backupMaster   = UdpSettings.udpMaster;
    UdpSettings.udpMaster     = false;
    CheckPayload(actualPayload, strlen(actualPayload));
    UdpSettings.udpMaster     = backupMaster;
  }
}

static void udp_save_settings() {
  serialize_esp_settings_to_path(esp_settings_path);
}

void udp_load_settings() {
  File f = LittleFS.open(esp_settings_path, "r");
  if (!f) return;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return;

  JsonObjectConst u = doc[F("udp")];
  if (u.isNull()) return;

  const uint8_t m = u[F("mode")] | (uint8_t)UDP_MODE_LISTEN;
  Udp_mode = (m <= UDP_MODE_BROADCAST) ? m : (uint8_t)UDP_MODE_OFF;

  UdpSettings.udpMaster   = (Udp_mode == UDP_MODE_BROADCAST);
  UdpSettings.udpReciever = (Udp_mode == UDP_MODE_LISTEN);

  const uint16_t p = u[F("port")] | UDP_DEFAULT_PORT;
  udpPort = (p > 0) ? p : UDP_DEFAULT_PORT;
}

// ---- loop ------
void handleUdpSync_loop() {
  if (udp_rebind_req) {
    udp_rebind_req = false;
    udp_bind();
  }

  if (WiFi.status() != WL_CONNECTED) {
    udp_connected = 0;
    return;
  }

  if (WiFi.localIP() != udp_last_ip) {
    udp_last_ip = WiFi.localIP();
    udp_bind();
    return;
  }

  if (Udp_mode == UDP_MODE_OFF) return;

  const int size = udp.parsePacket();
  if (size > 0) {
    const IPAddress from = udp.remoteIP();
    const uint16_t  port = udp.remotePort();
    const int got = udp.read((uint8_t*)udp_rx, sizeof(udp_rx) - 1);
    if (got > 0) {
      udp_rx[got] = '\0';
      udp_connected = 1;
      udp_handle_packet(udp_rx, (size_t)got, from, port);
    }
  }

  if (Udp_mode == UDP_MODE_BROADCAST) {
    const uint32_t now = millis();
    if (now - udp_last_beacon >= UDP_BEACON_MS) {
      udp_last_beacon = now;
      char out[160];
      const size_t n = udp_build_identity(out, sizeof(out));
      udp_reply(IPAddress(255, 255, 255, 255), udpPort, out, n);
    }
  }
}

// ---- HTTP -----
void udp_send_json(Print& out) {
  char ipbuf[16];
  ip_to_cstr(WiFi.localIP(), ipbuf, sizeof(ipbuf));

  JsonOut j(out);
  j.obj();
  j.u(F("conn"),   udp_connected);
  j.u(F("port"),   udpPort);
  j.s(F("mode"),   udp_mode_str());
  j.u(F("mode_n"), Udp_mode);
  j.u(F("listen"), UDP_LOCAL_PORT);
  j.s(F("ip"),     ipbuf);
  j.end();
}

static void udp_send_status(AsyncWebServerRequest* request) {
  AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
  response->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  udp_send_json(*response);
  request->send(response);
}

static void udp_send_list(AsyncWebServerRequest* request) {
  AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
  response->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));

  JsonOut j(*response);
  j.arr();

  const int count = discoveredDeviceCount;
  for (int i = 0; i < count && i < MAX_DISCOVERED_DEVICES; i++) {
    j.obj();
    j.s(F("ip"), discoveredDevices[i].ip);

    // "PONG|<type>|<sub_type>|<mode>"
    char buf[64];
    copy_cstr(buf, sizeof(buf), discoveredDevices[i].type);

    char* first = strchr(buf, '|');
    char* lastPipe = strrchr(buf, '|');
    bool formatValid = false;
    if (first != nullptr && lastPipe != nullptr && lastPipe != first) {
      char* modePtr = lastPipe + 1;
      if (strcmp(modePtr, "master") == 0 || strcmp(modePtr, "slave") == 0 ||
          strcmp(modePtr, "standalone") == 0) {
        *lastPipe = '\0';
        j.s(F("type"), first + 1);
        j.s(F("mode"), modePtr);
        formatValid = true;
      }
    }
    if (!formatValid) {
      j.s(F("type"), buf);
      j.s(F("mode"), "unknown");
    }
    j.u(F("seen"), discoveredDevices[i].lastSeen);
    j.end();
  }

  j.end();
  request->send(response);
}

static void udp_set_handler(AsyncWebServerRequest* request) {
  bool changed = false;

  if (request->hasArg("mode")) {
    udp_set_mode((uint8_t)atoi(request->arg("mode").c_str()));
    changed = true;
  }
  if (request->hasArg("port")) {
    const long p = atol(request->arg("port").c_str());
    if (p > 0 && p <= 65535) { udpPort = (uint16_t)p; changed = true; }
  }
  if (request->hasArg("listen")) {
    udp_rebind_req = true;
    changed = true;
  }

  if (changed) udp_save_settings();
  request->send(changed ? 200 : 400, F("text/plain"), changed ? F("OK") : F("ERR"));
}

void serverOn_UDP() {
  server.on(serverURL_UDP_list,     HTTP_GET,  udp_send_status);
  server.on(serverURL_get_UDP,      HTTP_GET,  udp_send_status);
  server.on(serverURL_set_UDP,      HTTP_ANY,  udp_set_handler);
  server.on("/udp/devices",         HTTP_GET,  udp_send_list);

  server.on(serverURL_UDP_discover, HTTP_GET, [](AsyncWebServerRequest* request) {
    discoveredDeviceCount = 0;
    discoverSameModules();
    request->send(200, F("text/plain"), F("Searching started..."));
  });

  server.on(serverURL_get_HTML, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncWebServerResponse* response = request->beginResponse_P(200, F("text/html"),
                                                                udp_html_gz, udp_html_gz_len);
    response->addHeader(F("Content-Encoding"), F("gzip"));
    response->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
    request->send(response);
  });
}

#endif 