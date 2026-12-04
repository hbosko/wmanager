#pragma once

// Do not request more often than 5 seconds (WiFi.scanNetworks(true) is async).
void scanWifi(Print& output) {
  JsonOut j(output);
  j.arr();

  const int n = WiFi.scanComplete();

  if (n == WIFI_SCAN_RUNNING) {
    j.s(nullptr, "scanning");
  }
  else if (n == WIFI_SCAN_FAILED) {
    WiFi.scanNetworks(true);
    j.s(nullptr, "scanning");
  }
  else if (n == 0) {
    j.s(nullptr, "wifiNotFound");
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
  }
  else {
    const int max_n = (n > (int)WIFI_SCAN_MAX) ? (int)WIFI_SCAN_MAX : n;
    uint8_t indices[WIFI_SCAN_MAX];
    for (int i = 0; i < max_n; i++) indices[i] = (uint8_t)i;

    for (int i = 0; i < max_n; i++) {
      for (int k = i + 1; k < max_n; k++) {
        if (WiFi.RSSI(indices[k]) > WiFi.RSSI(indices[i])) {
          uint8_t t = indices[i]; indices[i] = indices[k]; indices[k] = t;
        }
      }
    }

    for (int i = 0; i < max_n; i++) {
      const uint8_t idx = indices[i];
      char ssid[33];
      copy_cstr(ssid, sizeof(ssid), WiFi.SSID(idx).c_str());
      if (ssid[0] == '\0') continue;

      const uint8_t* bssid = WiFi.BSSID(idx);
      char bssid_str[18] = "";
      if (bssid != nullptr) {
        snprintf(bssid_str, sizeof(bssid_str), "%02X:%02X:%02X:%02X:%02X:%02X",
                 bssid[0], bssid[1], bssid[2], bssid[3], bssid[4], bssid[5]);
      }

      j.obj();
      j.i(F("rssi"),   WiFi.RSSI(idx));
      j.i(F("ql"),     getRSSIasQuality((int8_t)WiFi.RSSI(idx)));
      j.s(F("ssid"),   ssid);
      j.s(F("bssid"),  bssid_str);
      j.u(F("ch"),     WiFi.channel(idx));
      j.u(F("secure"), (unsigned long)WiFi.encryptionType(idx));
      #if defined(ESP8266)
        j.b(F("hidden"), WiFi.isHidden(idx));
      #else
        j.b(F("hidden"), false);
      #endif
      j.end();
    }

    WiFi.scanDelete();
    WiFi.scanNetworks(true);
  }

  j.end();
}

static uint8_t i2c_probe(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission();
}

void scan_i2c(Print& output) {
  if (!MODULE_I2C) {
    output.print(F("{\"err\":\"I2C off\"}"));
    return;
  }

  JsonOut j(output);
  j.arr();
  bool foundAny = false;

  constexpr uint32_t SCAN_BUDGET_MS = 1500;
  const uint32_t started = millis();
  uint8_t timeouts = 0;

  for (uint8_t address = 1; address < 127; address++) {
    if (millis() - started > SCAN_BUDGET_MS) break;
    const uint8_t error = i2c_probe(address);

    if (error == 5) { if (++timeouts >= 3) break; } else timeouts = 0;

    // 0 = ACK, 4 = other error (the device is there but busy)
    if (error == 0 || error == 4) {
      char hexStr[16];
      if (error == 0) snprintf(hexStr, sizeof(hexStr), "0x%02X", address);
      else            snprintf(hexStr, sizeof(hexStr), "0x%02X_error", address);
      j.s(nullptr, hexStr);
      foundAny = true;
    }
    delay(0);
  }

  if (!foundAny) j.s(nullptr, "no addresses");
  j.end();
}
