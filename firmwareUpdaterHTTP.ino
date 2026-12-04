// Remote firmware update over HTTP (triggered from MQTT).
// Not finished, Lazy FoX--
//   {
//     "upd": true, "deleteFS": false, "type": "SENSOR", "board": "esp8266",
//     "file": "sensor_0.5.8.bin", "version": "0.5.8",
//     "url": "http://9.11.12.13/files/esp8266/sensor/sensor_0.5.8.bin"
//   }

#ifdef FIRMWARE_UPDATE

void httpUpdate_init() {
  #if defined(ESP8266)
    ESPhttpUpdate.setClientTimeout(2000);
    DEBUG_PRINTLN(F("ESPhttpUpdate ready"));
  #else
    httpUpdate.setClientTimeout(2000);
    DEBUG_PRINTLN(F("httpUpdate ready"));
  #endif
}

void httpUpdate_loop() {
  if (!OTA_fw_update || OTA_fw_update_running) return;

  OTA_fw_update_running = true;
  do_fw_upgrade(FW_file_url, fw_deleteFS);
  OTA_fw_update         = false;
  OTA_fw_update_running = false;
}

// Compares "1.2.10" style versions field by field, numerically.
// Returns <0 if a < b, 0 if equal, >0 if a > b.
// FIX: plain strcmp() made "0.0.10" look older than "0.0.9".
// A trailing pre-release tag ("2.0.0-beta") counts as OLDER than "2.0.0".
static int version_compare(const char* a, const char* b) {
  for (;;) {
    // skip separators (NOT '-' : a leading '-' marks a pre-release)
    while (*a == '.' || *a == 'v') a++;
    while (*b == '.' || *b == 'v') b++;

    if (*a == '\0' && *b == '\0') return 0;
    // a pre-release tag ("2.0.0-beta") is OLDER than the release ("2.0.0")
    if (*a == '\0') return (*b == '-') ? 1 : -1;
    if (*b == '\0') return (*a == '-') ? -1 : 1;
    if (*a == '-' && *b != '-') return -1;
    if (*b == '-' && *a != '-') return 1;

    char* ea = nullptr;
    char* eb = nullptr;
    const long na = strtol(a, &ea, 10);
    const long nb = strtol(b, &eb, 10);

    if (ea == a || eb == b) { 
      return strcmp(a, b);
    }
    if (na != nb) return (na < nb) ? -1 : 1;

    a = ea;
    b = eb;
  }
}

void CheckPayload_fw(const char* payload, size_t len) {
  JsonDocument fw_doc;
  const DeserializationError error = deserializeJson(fw_doc, payload, len);
  if (error) {
    DEBUG_PRINTF_P("fw json error: %s\n", error.c_str());
    return;
  }

  if (!(fw_doc[F("upd")] | false)) return;

  const char* fw_version = fw_doc[F("version")] | "";
  const char* fw_board   = fw_doc[F("board")]   | "";
  const char* url_cand   = fw_doc[F("url")]     | "";
  const bool  del_fs     = fw_doc[F("deleteFS")] | false;

  if (url_cand[0] == '\0') {
    DEBUG_PRINTLN(F("fw: empty url"));
    return;
  }

  if (strlen(url_cand) >= sizeof(FW_file_url)) {
    DEBUG_PRINTLN(F("fw: url too long"));
    update_failed("url too long");
    return;
  }
  copy_cstr(FW_file_url, sizeof(FW_file_url), url_cand);
  fw_deleteFS = del_fs;

  if (strcmp(fw_board, FW_BOARD_TYPE_STR) != 0) {
    DEBUG_PRINTLN(F("fw: wrong board"));
    return;
  }

  const int cmp = version_compare(FIRMWARE_VERSION, fw_version);
  if (cmp >= 0) {
    DEBUG_PRINTLN(F("fw: up to date, no update"));
    return;
  }

  OTA_fw_update = true;
  DEBUG_PRINTLN(F("fw: update queued"));
}

void do_fw_upgrade(const char* server_file, bool deleteFS) {
  DEBUG_PRINTF_P("fw: updating from %s (fs=%d)\n", server_file, (int)deleteFS);

  WiFiClient updClient;
  t_httpUpdate_return ret = HTTP_UPDATE_NO_UPDATES;

  #if defined(ESP8266)
    ESPhttpUpdate.rebootOnUpdate(false);
    ESPhttpUpdate.onStart(update_started);
    ESPhttpUpdate.onEnd(update_finished);
    ESPhttpUpdate.onProgress(update_progress);
    ESPhttpUpdate.onError(update_error);
    ret = deleteFS ? ESPhttpUpdate.updateFS(updClient, server_file)
                   : ESPhttpUpdate.update(updClient, server_file);
  #else
    httpUpdate.rebootOnUpdate(false);
    httpUpdate.onStart(update_started);
    httpUpdate.onEnd(update_finished);
    httpUpdate.onProgress(update_progress);
    httpUpdate.onError(update_error);
    ret = deleteFS ? httpUpdate.updateSpiffs(updClient, server_file)
                   : httpUpdate.update(updClient, server_file);
  #endif

  switch (ret) {
    case HTTP_UPDATE_FAILED:
      #if defined(ESP8266)
        DEBUG_PRINTF_P("fw failed (%d): %s\n", ESPhttpUpdate.getLastError(),
                       ESPhttpUpdate.getLastErrorString().c_str());
        update_failed(ESPhttpUpdate.getLastErrorString().c_str());
      #else
        DEBUG_PRINTF_P("fw failed (%d): %s\n", httpUpdate.getLastError(),
                       httpUpdate.getLastErrorString().c_str());
        update_failed(httpUpdate.getLastErrorString().c_str());
      #endif
      break;

    case HTTP_UPDATE_NO_UPDATES:
      DEBUG_PRINTLN(F("fw: no update on server"));
      break;

    case HTTP_UPDATE_OK:
      DEBUG_PRINTLN(F("fw: OK, rebooting"));
      esp_reboot = true;
      break;
  }
}

#endif
