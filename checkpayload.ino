void CheckPayload(const char* payload, size_t len) {
  if (payload == nullptr || len == 0) return;

  if (len >= 7 && strncmp(payload, "ESP-rbt", 7) == 0) {
    DEBUG_PRINTLN(F("Reboot via WS/UDP/MQTT"));
    esp_reboot = true;
    return;
  }

  #ifdef ENABLE_UDP
    if (UdpSettings.udpMaster
        && payload[0] != '$'
        && payload[0] != '~') {
      if (millis() - udp_last_send > UDP_RELAY_MIN_MS) {
        sendUdpUnicastToGroup(payload, len);
      }
    }
  #endif
}
