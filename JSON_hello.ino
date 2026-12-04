
uint8_t heapFragmentation() {
#if defined(ESP8266)
  return static_cast<uint8_t>(ESP.getHeapFragmentation());
#elif defined(ESP32)
  const uint32_t freeHeap = ESP.getFreeHeap();
  if (freeHeap == 0) return 100;
  const uint32_t largestBlock = ESP.getMaxAllocHeap();
  return static_cast<uint8_t>(100U - ((largestBlock * 100U) / freeHeap));
#else
  return 0;
#endif
}


void ESPinfo(Print& output) {
  JsonOut j(output);

  char ipbuf[16];
  ip_to_cstr(WiFi.localIP(), ipbuf, sizeof(ipbuf));

  uint8_t mac_raw[6] = {0};
  WiFi.macAddress(mac_raw);
  char mac[18];
  snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac_raw[0], mac_raw[1], mac_raw[2], mac_raw[3], mac_raw[4], mac_raw[5]);

  char up_buf[16];
  char ram_buf[16];
  char flash_buf[16];
  getUptime(up_buf, sizeof(up_buf));
  const uint32_t free_heap = ESP.getFreeHeap();
  formatBytesToString(free_heap, ram_buf, sizeof(ram_buf));
  #if defined(ESP8266)
    formatBytesToString(ESP.getFlashChipRealSize(), flash_buf, sizeof(flash_buf));
  #else
    formatBytesToString(ESP.getFlashChipSize(), flash_buf, sizeof(flash_buf));
  #endif

  j.obj();

  j.obj(F("info"));
  j.s(F("ssid"),      WiFi.SSID().c_str());
  j.s(F("name"),      device_name);
  j.s(F("chp_id"),    chipID_str);
  j.s(F("ip"),        ipbuf);
  j.s(F("mac"),       mac);
  j.s(F("brd"),       clean_board_name);
  j.s(F("fw"),        FIRMWARE_VERSION);
  j.s(F("modul"),     MODULE_TYPE(conf_type));
  j.s(F("sub_modul"), MODULE_sub_TYPE(conf_sub_type));
  j.i(F("rssi_ql"),   getRSSIasQuality((int8_t)WiFi.RSSI()));
  j.i(F("rssi"),      WiFi.RSSI());
  j.u(F("mhz"),       ESP.getCpuFreqMHz());
  j.s(F("up"),        up_buf);
  j.f(F("ram_free"),  formatBytesToFloat(free_heap));
  j.s(F("ram_free_str"), ram_buf);
  j.s(F("flash"),     flash_buf);
  j.s(F("json"),      ARDUINOJSON_VERSION);
  j.u(F("heap_frag"), heapFragmentation());
  #if defined(ESP8266)
    j.s(F("SDK"),     system_get_sdk_version());
    j.s(F("rst"),     ESP.getResetReason().c_str());
    j.u(F("heap_max_block"), ESP.getMaxFreeBlockSize());
  #elif defined(ESP32)
    j.u(F("chiprev"),        ESP.getChipRevision());
    j.s(F("chipmodel"),      ESP.getChipModel());
    j.u(F("chipcores"),      ESP.getChipCores());
    j.u(F("heap_total"),     ESP.getHeapSize());
    j.u(F("heap_used"),      ESP.getHeapSize() - free_heap);
    j.u(F("heap_max_block"), ESP.getMaxAllocHeap());
    j.u(F("heap_min_free"),  ESP.getMinFreeHeap());
    j.s(F("SDK"),            ESP.getSdkVersion());
    j.s(F("rst"),            getResetReason_esp32());
  #endif
  j.end();

  j.obj(F("clients"));
  j.s(F("HTTP"),      HTTP_client);
  j.s(F("LOGIN"),     LOGIN_client);
  j.s(F("LOGOUT"),    LOGOUT_client);
  j.s(F("WS"),        WS_client);
  j.s(F("BRD"),       Settings_client);
  j.s(F("notfound"),  NotFound_client);
  j.s(F("Wifi_edit"), wifi_edit_client);
  j.u(F("loged_out"), client_loged_out);
  j.end();

  j.obj(F("conn"));
  j.u(F("HTTP"), WIFI_connected);
  j.u(F("MQTT"), MQTT_connected);
  j.u(F("MDNS"), MDNS_connected);
  #ifdef ENABLE_UDP
    j.u(F("UDP"), udp_connected);
  #else
    j.u(F("UDP"), 0);
  #endif
  j.end();

  j.obj(F("udp"));
  #ifdef ENABLE_UDP
    j.u(F("conn"), udp_connected);
    j.u(F("port"), udp_get_port());
    j.s(F("mode"), udp_mode_str());
  #else
    j.u(F("conn"), 0);
    j.u(F("port"), 0);
    j.s(F("mode"), "off");
  #endif
  j.end();

  j.obj(F("services"));
  j.u(F("HTTP"), HTTP_enabled);
  j.u(F("WS"),   WS_enabled);
  j.u(F("MDNS"), MDNS_enabled);
  j.u(F("OTA"),  OTA_enabled);
  j.end();

  j.end();
}

size_t ESPinfo_json(char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return 0;

  BufPrint sink(out, out_len);
  ESPinfo(sink);
  out[sink.len] = '\0';
  return sink.overflow ? 0 : sink.len;
}
