// https://github.com/IPdotSetAF/ESPAsyncHTTPUpdateServer
//path: ip:/esp/fw

enum FwStatus : uint8_t {
  FW_status_START    = 0,
  FW_status_FINISH   = 1,
  FW_status_ERROR    = 2,
  FW_status_FAILED   = 3,
  FW_status_PROGRESS = 4
};

void init_firmwareUpdater() {
  updateServer.setup(&server, serverURL_ESP_fw);

  updateServer.onUpdateBegin = [](const UpdateType type, int& result) {
    (void)result;
    DEBUG_PRINTF_P("Update started, type %d\n", (int)type);
    update_started();
  };

  Update.onProgress([](size_t progress, size_t total) {
    update_progress((int)progress, (int)total);
  });

  updateServer.onUpdateEnd = [](const UpdateType type, int& result) {
    DEBUG_PRINTF_P("Update finished, type %d result %d\n", (int)type, result);
    if (result == 0) update_finished();
    else             update_error(result);
  };
}

bool fw_update(uint8_t state, const char* msg, char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return false;

  JsonDocument doc;
  JsonObject info = doc[F("info")].to<JsonObject>();

  switch (state) {
    case FW_status_FINISH:   info[F("st")]   = F("Finish"); break;
    case FW_status_START:    info[F("upgr")] = F("Start");  break;
    case FW_status_ERROR:    info[F("st")]   = F("Error");    info[F("msg")] = msg; break;
    case FW_status_FAILED:   info[F("st")]   = F("Failed");   info[F("msg")] = msg; break;
    case FW_status_PROGRESS: info[F("st")]   = F("Progress"); info[F("msg")] = msg; break;
    default: break;
  }

  char ipbuf[16];
  ip_to_cstr(WiFi.localIP(), ipbuf, sizeof(ipbuf));

  info[F("name")] = device_name;
  info[F("ip")]   = ipbuf;
  info[F("brd")]  = F(ARDUINO_BOARD);
  info[F("ver")]  = FIRMWARE_VERSION;
  #ifdef ENABLE_MQTT
    info[F("modul")]     = MODULE_TYPE(conf_type);
    info[F("sub_modul")] = MODULE_sub_TYPE(conf_sub_type);
  #endif

  BufPrint sink(out, out_len);
  serializeJson(doc, sink);
  out[sink.len] = '\0';
  return sink.len > 0;
}


static void fw_status_publish(uint8_t state, const char* msg) {
  #ifdef ENABLE_MQTT
    char buf[320];
    if (fw_update(state, msg, buf, sizeof(buf))) notifyClients(mqtt_firmware_status, buf);
  #else
    (void)state; (void)msg;
  #endif
}

void update_started() {
  DEBUG_PRINTLN(F("FW: update started"));
  notifyClients(notify_evt, "Firmware update starting");
  fw_status_publish(FW_status_START, "0");
  OTA_fw_update_running = true;
}

void update_finished() {
  DEBUG_PRINTLN(F("FW: update finished"));
  notifyClients(notify_evt, "Firmware update done!");
  fw_status_publish(FW_status_FINISH, "0");
  OTA_fw_update_running = false;
}

void update_progress(int cur, int total) {
  const int percent = (total > 0) ? (cur * 100) / total : 0;

  char sendData[40];
  snprintf(sendData, sizeof(sendData), "%d%% (%d/%d B)", percent, cur, total);
  DEBUG_PRINTF_P("FW: %s\n", sendData);

  #ifdef ENABLE_MQTT

    static int last_bucket = -1;
    const int bucket = percent / 10;
    if (bucket != last_bucket) {
      last_bucket = bucket;
      fw_status_publish(FW_status_PROGRESS, sendData);
    }
  #endif

  OTA_fw_update_running = true;
}

void update_error(int err) {
  char sendData[12];
  snprintf(sendData, sizeof(sendData), "%d", err);
  DEBUG_PRINTF_P("FW: fatal error %d\n", err);
  fw_status_publish(FW_status_ERROR, sendData);
  OTA_fw_update_running = false;
}

void update_failed(const char* err) {
  DEBUG_PRINTF_P("FW: failed: %s\n", err ? err : "?");
  fw_status_publish(FW_status_FAILED, err ? err : "?");
  OTA_fw_update_running = false;
}
