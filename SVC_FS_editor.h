#ifdef ENABLE_FS_Editor

static SPIFFSEditor fs_editor_instance =
  #if defined(ESP32)
    SPIFFSEditor(LittleFS,
                 #ifdef PASSWD_PROTECTED
                   login_username, login_password
                 #else
                   "", ""
                 #endif
                );
  #else
    SPIFFSEditor(
                 #ifdef PASSWD_PROTECTED
                   login_username, login_password,
                 #else
                   "", "",
                 #endif
                 LittleFS);
  #endif

void init_FS_editor() {
  server.on("/fs-status", HTTP_GET, [](AsyncWebServerRequest* request) {
    size_t totalBytes = 0;
    size_t usedBytes  = 0;

    #if defined(ESP32)
      totalBytes = LittleFS.totalBytes();
      usedBytes  = LittleFS.usedBytes();
    #else
      FSInfo fs_info;
      LittleFS.info(fs_info);
      totalBytes = fs_info.totalBytes;
      usedBytes  = fs_info.usedBytes;
    #endif

    char buf[64];
    snprintf(buf, sizeof(buf), "{\"total\":%lu,\"used\":%lu}", (unsigned long)totalBytes, (unsigned long)usedBytes);
    request->send(200, F("application/json"), buf);
  });

  server.addHandler(&fs_editor_instance);
}

#endif
