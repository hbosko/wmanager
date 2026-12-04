
static void print_escaped(AsyncResponseStream* r, const char* s);

void startSoftAccessPoint(const char* ap_ssid, const char* ap_pass, const IPAddress& ip, const IPAddress& gw) {

  #if defined(ESP8266)
    WiFi.persistent(false);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    WiFi.disconnect(true);
    delay(50);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setOutputPower(12.0);
  #elif defined(ESP32)
    WiFi.setSleep(false);
    WiFi.disconnect();
    WiFi.mode(WIFI_AP_STA);
  #endif

  apActive = true;
  AP_count = 0;
  DEBUG_PRINTLN(F(" -- initAP -- "));

  WiFi.softAPConfig(ip, gw, subnetMask);
  if (!WiFi.softAP(ap_ssid, ap_pass, WIFI_CHANNEL, 0, MAX_CLIENTS)) {
    DEBUG_PRINTLN(F("softAP failed - retrying with default IP"));
    WiFi.softAP(ap_ssid, ap_pass, WIFI_CHANNEL, 0, MAX_CLIENTS);
  }

  dnsServer.stop();
  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(53, "*", WiFi.softAPIP());

  DEBUG_PRINTF_P("AP '%s' up, portal http://%s\n", ap_ssid, localIPURL);
}

static void portal_ok(AsyncWebServerRequest* request, const char* text) {
  AsyncWebServerResponse* r = request->beginResponse(200, F("text/plain"), text);
  r->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  r->addHeader(F("Connection"), F("close"));
  request->send(r);
}

static void portal_redirect(AsyncWebServerRequest* request) {
  if (!apActive) { request->send(404); return; }
  request->redirect(localIPURL);
}

void initAP_path() {
  server.on("/connecttest.txt", HTTP_ANY, [](AsyncWebServerRequest* request) {
    portal_ok(request, "Microsoft Connect Test");
  });
  server.on("/ncsi.txt", HTTP_ANY, [](AsyncWebServerRequest* request) {
    portal_ok(request, "Microsoft NCSI");
  });
  server.on("/dnsprobe", HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });
  server.on("/wpad.dat",  HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });
  server.on("/generate_204", HTTP_ANY, [](AsyncWebServerRequest* request) { portal_redirect(request); });
  server.on("/gen_204",      HTTP_ANY, [](AsyncWebServerRequest* request) { portal_redirect(request); });
  server.on("/redirect",     HTTP_ANY, [](AsyncWebServerRequest* request) { portal_redirect(request); });
  server.on("/hotspot-detect.html", HTTP_ANY, [](AsyncWebServerRequest* request) { portal_redirect(request); });
  server.on("/canonical.html",   HTTP_ANY, [](AsyncWebServerRequest* request) { portal_redirect(request); });
  server.on("/success.txt",      HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });
  server.on("/favicon.ico", HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });

  server.on("/scan-async", HTTP_GET, [](AsyncWebServerRequest* request) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
    request->send(200, "text/plain", F("OK"));
  });

  server.on("/get-networks", HTTP_GET, [](AsyncWebServerRequest* request) {
    const int n = WiFi.scanComplete();

    if (n == WIFI_SCAN_RUNNING) {
      request->send(200, "text/html", F("<div>Scanning...</div>"));
      return;
    }
    if (n == WIFI_SCAN_FAILED) {
      request->send(200, "text/html", F("<div>Scan failed - press SCAN again.</div>"));
      return;
    }
    if (n <= 0) {
      request->send(200, "text/html", F("<div>No WiFi in range.</div>"));
      return;
    }

    const int max_n = (n > (int)WIFI_SCAN_MAX) ? (int)WIFI_SCAN_MAX : n;
    uint8_t indices[WIFI_SCAN_MAX];
    for (int i = 0; i < max_n; i++) indices[i] = (uint8_t)i;

    // sort by RSSI, strongest first
    for (int i = 0; i < max_n; i++) {
      for (int j = i + 1; j < max_n; j++) {
        if (WiFi.RSSI(indices[j]) > WiFi.RSSI(indices[i])) {
          uint8_t t = indices[i]; indices[i] = indices[j]; indices[j] = t;
        }
      }
    }

    AsyncResponseStream* response = request->beginResponseStream(F("text/html"));

    char seen[WIFI_SCAN_MAX][33];
    uint8_t seen_n = 0;

    for (int i = 0; i < max_n; i++) {
      const uint8_t idx = indices[i];
      const int ql = getRSSIasQuality((int8_t)WiFi.RSSI(idx));

      char ssid_p[33];
      copy_cstr(ssid_p, sizeof(ssid_p), WiFi.SSID(idx).c_str());
      if (ssid_p[0] == '\0') continue;

      // duplicate SSID 
      bool dup = false;
      for (uint8_t k = 0; k < seen_n; k++) {
        if (strcmp(seen[k], ssid_p) == 0) { dup = true; break; }
      }
      if (dup) continue;
      if (seen_n < WIFI_SCAN_MAX) copy_cstr(seen[seen_n++], sizeof(seen[0]), ssid_p);

      response->print(F("<a href='#' class='link' onclick=\"c(this);return false\">&#128246; <span>"));
      print_escaped(response, ssid_p);
      response->print(F("</span> ("));
      response->print(ql);
      response->print(F("%)</a>"));
    }

    request->send(response);
    WiFi.scanDelete();
  });

  server.on("/library/test/success.html", HTTP_ANY, [](AsyncWebServerRequest* request) {
    portal_redirect(request);
  });

}

void connectToWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  delay(100);

  DEBUG_PRINTLN(F("Connecting to Wi-Fi..."));
  WiFi.begin(WMconfig.WMssid, WMconfig.WMpass);

  wifiMillis      = millis();
  wifi_connecting = true;
  WIFI_connected  = 0;
}

#if defined(ESP8266)
  void onWifiConnect(const WiFiEventStationModeGotIP& event) {
    (void)event;
    AP_count       = 0;
    apActive       = false;
    WIFI_connected = 1;
    DEBUG_PRINTLN(F("Connected to Wi-Fi (Got IP)."));
  }

  void onWifiDisconnect(const WiFiEventStationModeDisconnected& event) {
    (void)event;
    WIFI_connected = 0;
    DEBUG_PRINTLN(F("Disconnected from Wi-Fi."));
  }
#elif defined(ESP32)
  void WiFiGotIP(WiFiEvent_t event, WiFiEventInfo_t info) {
    (void)event; (void)info;
    WIFI_connected = 1;
    AP_count       = 0;
    apActive       = false;
    char ipbuf[16];
    ip_to_cstr(WiFi.localIP(), ipbuf, sizeof(ipbuf));
    DEBUG_PRINTF_P("WiFi connected, IP: %s\n", ipbuf);
  }

  void WiFiStationDisconnected(WiFiEvent_t event, WiFiEventInfo_t info) {
    (void)event;
    WIFI_connected = 0;
    DEBUG_PRINTF_P("WiFi disconnected, reason: %d\n", (int)info.wifi_sta_disconnected.reason);
  }
#endif


void init_CUSTOM_WIFI() {
  #if defined(ESP8266)
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
  #elif defined(ESP32)
    WiFi.setSleep(false);
  #endif

  DEBUG_PRINTLN(F(ARDUINO_BOARD));

  if (!LittleFS.exists(wifiPath)) {
    DEBUG_PRINTLN(F("WiFi config not found - starting SoftAP"));
    apActive  = true;
    firstBoot = true;
    startSoftAccessPoint(softAPname, softAP_PASS, localIP, gatewayIP);
    return;
  }

  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  delay(5);
  WiFi.mode(WIFI_STA);

  apActive  = false;
  firstBoot = false;

  if (!read_Wifi_from_FS()) {
    DEBUG_PRINTLN(F("wifi.json unreadable - starting SoftAP"));
    apActive  = true;
    firstBoot = true;
    startSoftAccessPoint(softAPname, softAP_PASS, localIP, gatewayIP);
    return;
  }

  #if defined(ESP8266)
    WiFi.setAutoConnect(false);
    WiFi.setAutoReconnect(true);
    WiFi.onStationModeGotIP(onWifiConnect);
    WiFi.onStationModeDisconnected(onWifiDisconnect);
    WiFi.hostname(device_name);
  #elif defined(ESP32)
    WiFi.onEvent(WiFiGotIP, ARDUINO_EVENT_WIFI_STA_GOT_IP);
    WiFi.setHostname(device_name);
  #endif

  connectToWifi();
}

void loop_CUSTOM_WIFI() {
  if (apActive) dnsServer.processNextRequest();

  if (wifi_connecting) {
    if (WiFi.status() == WL_CONNECTED) {
      WiFi.setAutoReconnect(true);
      AP_count        = 0;
      apActive        = false;
      wifi_connecting = false;
      WIFI_connected  = 1;

      dnsServer.stop();
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      DEBUG_PRINTLN(F("Wi-Fi connected."));
    }
    else if (millis() - wifiMillis >= WIFI_TIMEOUT) {
      DEBUG_PRINTLN(F("Wi-Fi connect timeout."));
      AP_count++;
      wifi_connecting = false;
      WIFI_connected  = 0;

      if (AP_count >= WIFI_AP_AFTER_TRIES && !apActive) {
        DEBUG_PRINTLN(F("SoftAP warmup..."));
        startSoftAccessPoint(softAPname, softAP_PASS, localIP, gatewayIP);
      }
    }
  }

  if (millis() - WM_loop > interval_5s) {
    WM_loop = millis();

    if (!apActive && WiFi.status() != WL_CONNECTED && !wifi_connecting) {
      DEBUG_PRINTLN(F("WiFi lost, reconnecting..."));
      connectToWifi();
    }
    else if (!apActive && WiFi.status() == WL_CONNECTED) {
      WIFI_connected = 1;
    }

    if (apActive) {
      #if defined(ESP8266)
        if (WiFi.status() == WL_DISCONNECTED) wifi_station_disconnect();
      #endif

      if (lastTryInAp == 0) lastTryInAp = millis();

      const bool have_creds = (WMconfig.WMssid[0] != '\0') && (strcmp(WMconfig.WMssid, hardCode_SSID) != 0);
      if (!wifi_connecting && have_creds && (millis() - lastTryInAp >= RECONNECT_INTERVAL)) {
        lastTryInAp = millis();
        DEBUG_PRINTLN(F("[AP] retrying router..."));
        WiFi.begin(WMconfig.WMssid, WMconfig.WMpass);
        wifiMillis      = millis();
        wifi_connecting = true;
      }
    }


  }
}


void handle_wm_cmd(AsyncWebServerRequest* request) {

  const char* reply = "ERR: unknown command";
  bool acted = false;

  const int params = request->params();
  for (int i = 0; i < params; i++) {
    const AsyncWebParameter* p = request->getParam(i);
    if (!is_value_param(p)) continue;

    if (strcmp(p->name().c_str(), "rbt") == 0) {
      if (strcmp(p->value().c_str(), "1") == 0) {
        notifyClients(notify_evt, notify_OK);
        reply      = "OK - Rebooting...";
        esp_reboot = true;
        acted      = true;
      } else {
        notifyClients(notify_evt, notify_FAILED);
      }
    }
    else if (strcmp(p->name().c_str(), "wm") == 0) {
      if (strcmp(p->value().c_str(), "1") == 0) {
        notifyClients(notify_evt, "Reboot and switch to AP mode");
        reply      = "OK - Switching to AP mode...";
        deleteFile(wifiPath);

        WMconfig.WMssid[0] = '\0';
        WMconfig.WMpass[0] = '\0';
        esp_reboot = true;
        acted      = true;
      } else {
        notifyClients(notify_evt, notify_FAILED);
      }
    }
  }

  AsyncWebServerResponse* response = request->beginResponse(acted ? 200 : 400, F("text/plain"), reply);
  response->addHeader(F("Access-Control-Allow-Origin"), "*");
  request->send(response);
}


void handle_wifisave(AsyncWebServerRequest* request) {

  char new_host[sizeof(device_name)];
  char new_ssid[sizeof(WMconfig.WMssid)];
  char new_pass[sizeof(WMconfig.WMpass)];
  copy_cstr(new_host, sizeof(new_host), device_name);
  copy_cstr(new_ssid, sizeof(new_ssid), WMconfig.WMssid);
  copy_cstr(new_pass, sizeof(new_pass), WMconfig.WMpass);

  bool got_ssid = false, got_pass = false, changed = false;

  const int params = request->params();
  for (int i = 0; i < params; i++) {
    const AsyncWebParameter* p = request->getParam(i);
    if (!is_value_param(p)) continue;
    if (request->method() != HTTP_POST && !p->isPost()) continue;

    const char* name  = p->name().c_str();
    const char* value = p->value().c_str();

    if (strcmp(name, hostNameParam) == 0) {
      copy_cstr(new_host, sizeof(new_host), value);
      changed = true;
    }
    else if (strcmp(name, ssidParam) == 0) {
      copy_cstr(new_ssid, sizeof(new_ssid), value);
      got_ssid = true; changed = true;
    }
    else if (strcmp(name, passParam) == 0) {
      copy_cstr(new_pass, sizeof(new_pass), value);
      got_pass = true; changed = true;
    }
    #ifdef ENABLE_MQTT
    else if (strcmp(name, mqqtServerParam) == 0) {
      copy_cstr(WMconfig.WMmqttServer, sizeof(WMconfig.WMmqttServer), value);
      changed = true;
    }
    else if (strcmp(name, mqqtPortParam) == 0) {
      const long port = atol(value);
      if (port > 0 && port <= 65535) WMconfig.WMmqttPort = (uint16_t)port;
      changed = true;
    }
    else if (strcmp(name, mqqtUserParam) == 0) {
      copy_cstr(WMconfig.WMmqttUser, sizeof(WMconfig.WMmqttUser), value);
      changed = true;
    }
    else if (strcmp(name, mqqtPasswdParam) == 0) {
      copy_cstr(WMconfig.WMmqttPass, sizeof(WMconfig.WMmqttPass), value);
      changed = true;
    }
    else if (strcmp(name, mqqtPrefixParam) == 0) {
      copy_cstr(WMconfig.WMmqttPrefix, sizeof(WMconfig.WMmqttPrefix), value);
      changed = true;
    }
    #endif
  }

  if (!changed) {
    request->send(400, F("text/plain"), F("Err: Wrong WiFi data."));
    return;
  }
  if (got_ssid && new_ssid[0] == '\0') {
    request->send(400, F("text/plain"), F("Err: SSID is empty."));
    return;
  }

  const bool ssid_changed = got_ssid && strcmp(new_ssid, WMconfig.WMssid) != 0;
  const bool keep_old_pass = got_pass && new_pass[0] == '\0' && !ssid_changed && !firstBoot;

  if (new_host[0] != '\0') {
    copy_cstr(device_name, sizeof(device_name), new_host);
    WMconfig.WMhostName = device_name;
  }
  if (got_ssid) copy_cstr(WMconfig.WMssid, sizeof(WMconfig.WMssid), new_ssid);
  if (got_pass && !keep_old_pass) copy_cstr(WMconfig.WMpass, sizeof(WMconfig.WMpass), new_pass);

  if (!write_Wifi_to_FS(wifiPath)) {
    request->send(500, F("text/plain"), F("Err: could not write wifi.json."));
    return;
  }

  AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
  response->print(F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
                    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                    "<meta http-equiv='refresh' content='4;url=/'><style>"
                    "body{font:16px system-ui,sans-serif;background:#1e222b;color:#eee;"
                    "display:flex;align-items:center;justify-content:center;height:100vh;margin:0}"
                    ".b{background:#2d323f;padding:24px;border-radius:10px;text-align:center}"
                    "h2{color:#4fd1c5;margin:0 0 8px}p{color:#a0aec0;margin:0}</style></head><body>"
                    "<div class='b'><h2>Saved</h2><p>SSID: <b>"));
  print_escaped(response, WMconfig.WMssid);
  response->print(F("</b></p><p>Rebooting...</p></div></body></html>"));
  request->send(response);

  esp_reboot = true;
}

static void print_escaped(AsyncResponseStream* r, const char* s) {
  if (s == nullptr) return;
  const char* run = s;
  for (const char* p = s; ; p++) {
    const char c = *p;
    const char* rep = nullptr;
    switch (c) {
      case '&':  rep = "&amp;";  break;
      case '<':  rep = "&lt;";   break;
      case '>':  rep = "&gt;";   break;
      case '"':  rep = "&quot;"; break;
      case '\'': rep = "&#39;";  break;
      default: break;
    }
    if (rep != nullptr || c == '\0') {
      if (p > run) r->write((const uint8_t*)run, (size_t)(p - run));
      if (c == '\0') return;
      r->print(rep);
      run = p + 1;
    }
  }
}

const char HTTP_SCRIPT[] PROGMEM =
  "<script>"
  "function c(l){var s=l.querySelector('span');document.getElementById('ssid_id').value=s.innerText||s.textContent;document.getElementById('pass_id').focus();}"
  "function togglePass(i){var x=document.getElementById(i);x.type=x.type==='password'?'text':'password';}"
  "function sproziInOsvezi(){var d=document.getElementById('wifi-list-container');if(d)d.innerHTML='<div>⏳ Iskanje omrezij...</div>';fetch('/scan-async').then(()=>setTimeout(osveziSeznam,5000));}"
  "function osveziSeznam(){var d=document.getElementById('wifi-list-container');fetch('/get-networks').then(r=>r.text()).then(h=>{if(d)d.innerHTML=h;});}"
  "</script>";

const char HTTP_STYLE[] PROGMEM = 
  "<style>"
  "*{box-sizing:border-box;margin:0;padding:0;font-family:sans-serif;}"
  "body{background:#1e222b;color:#fff;padding:15px;display:flex;justify-content:center;align-items:center;min-height:100vh;}"
  ".container{width:100%;max-width:480px;}"
  ".info-card,form{background:#2d323f;box-shadow:0 10px 25px rgba(0,0,0,0.3);margin-bottom:10px;padding:10px;border-radius:12px;}"
  "h2,h3{font-size:1.2rem;}"
  "h3{font-size:1rem;text-transform:uppercase;color:#4fd1c5;padding-bottom:5px;}"
  ".info-card p{font-size:0.9rem;margin-bottom:8px;color:#a0aec0;}"
  ".form-row{display:flex;align-items:center;margin-bottom:12px;}"
  "label{font-size:0.9rem;width:130px;flex-shrink:0;}"
  ".mqform{color:#ed8936;}"
  ".input-container{flex-grow:1;position:relative;display:flex;flex-direction:column;}"
  "input[type='text'],input[type='password'],input[type='number']{background:#3f4453;border:1px solid transparent;border-radius:6px;color:#fff;padding:8px 12px;font-size:0.95rem;width:100%;outline:none;}"
  "input:focus{border-color:#63b3ed;}"
  ".show-pass{display:flex;align-items:center;justify-content:flex-end;gap:6px;margin-top:4px;}"
  ".show-pass label{width:auto;font-size:0.8rem;color:#a0aec0;}"
  "input[type='submit'],.scan-btn{background:#48bb78;color:#fff;border:none;border-radius:6px;padding:10px;font-size:1rem;font-weight:600;cursor:pointer;width:100%;text-transform:uppercase;text-align:center;display:block;text-decoration:none;}"
  "input[type='submit']:hover{background:#38a169;}"
  ".scan-btn{background:#4682b4;margin-top:15px;}"
  ".msg{margin-top:15px;font-size:0.8rem;color:#ed8936;text-align:center;background:rgba(255,255,255,0.05);padding:8px;border-radius:6px;}"
  ".link{background:#3f4453;color:#fff;margin:6px 0;padding:10px;display:block;border-radius:6px;text-decoration:none;font-size:0.9rem;}"
  "</style>";

void Send_AP_html(AsyncResponseStream *response) {
  response->print(F("<!DOCTYPE html><html>\n<head>\n<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0, user-scalable=no\">\n<title>WiFi Manager</title>\n"));

  response->print(FPSTR(HTTP_SCRIPT));
  response->print(FPSTR(HTTP_STYLE));

  response->print(F("<meta charset=\"UTF-8\">\n</head><body>\n"));
  response->print(F("<div class=\"container\">\n"));

  // Info kartica
  response->print(F("<div class=\"info-card\"><h2>"));
  print_escaped(response, clean_board_name);
  response->print(F(" | RSSI: "));
  response->print(getRSSIasQuality(WiFi.RSSI()));
  response->print(F(" %</h2></div>\n"));

  response->print(F("<form action=\""));
  response->print(serverURL_wifi_save);
  response->print(F("\" method=\"POST\" autocomplete=\"off\">\n<h3>WiFi</h3>\n"));

  // Host name
  response->print(F("<div class=\"form-row\"><label for=\"host_id\">Host name*</label><div class=\"input-container\"><input id=\"host_id\" required type=\"text\" name=\""));
  response->print(hostNameParam);
  response->print(F("\" value=\""));
  print_escaped(response, device_name);
  response->print(F("\" maxlength=\"20\" spellcheck=\"false\"></div></div>\n"));

  // WiFi SSID
  response->print(F("<div class=\"form-row\"><label for=\"ssid_id\">WiFi SSID</label><div class=\"input-container\"><input id=\"ssid_id\" required type=\"text\" name=\""));
  response->print(ssidParam);
  response->print(F("\" value=\""));
  print_escaped(response, (strlen(WMconfig.WMssid) > 0) ? WMconfig.WMssid : hardCode_SSID);
  response->print(F("\" maxlength=\"32\" spellcheck=\"false\"></div></div>\n"));

  // WiFi Passwd
  response->print(F("<div class=\"form-row\"><label for=\"pass_id\">WiFi Passwd</label><div class=\"input-container\"><input id=\"pass_id\" type=\"password\" name=\""));
  response->print(passParam);
  response->print(F("\" value=\""));
  print_escaped(response, (strlen(WMconfig.WMpass) > 0) ? WMconfig.WMpass : hardCode_PASS);
  response->print(F("\" maxlength=\"64\"><div class=\"show-pass\"><input type=\"checkbox\" id=\"show_w_p\" onclick=\"togglePass('pass_id')\"><label for=\"show_w_p\">View</label></div></div></div>\n"));

#ifdef ENABLE_MQTT
  response->print(F("<h3 style=\"margin-top:20px; color:#ed8936;\">MQTT</h3>\n"));

  // MQTT Server
  response->print(F("<div class=\"form-row\"><label class=\"mqform\" for=\"mqs_id\">MQTT Server</label><div class=\"input-container\"><input id=\"mqs_id\" type=\"text\" name=\""));
  response->print(mqqtServerParam);
  response->print(F("\" value=\""));
  print_escaped(response, WMconfig.WMmqttServer);
  response->print(F("\" maxlength=\"32\" spellcheck=\"false\"></div></div>\n"));

  // MQTT Port
  response->print(F("<div class=\"form-row\"><label class=\"mqform\" for=\"mqpo_id\">MQTT Port</label><div class=\"input-container\"><input id=\"mqpo_id\" type=\"number\" name=\""));
  response->print(mqqtPortParam);
  response->print(F("\" value=\""));
  response->print(WMconfig.WMmqttPort);
  response->print(F("\" maxlength=\"6\"></div></div>\n"));

  // MQTT User
  response->print(F("<div class=\"form-row\"><label class=\"mqform\" for=\"mqu_id\">MQTT User</label><div class=\"input-container\"><input id=\"mqu_id\" type=\"text\" name=\""));
  response->print(mqqtUserParam);
  response->print(F("\" value=\""));
  print_escaped(response, WMconfig.WMmqttUser);
  response->print(F("\" maxlength=\"32\" spellcheck=\"false\"></div></div>\n"));

  // MQTT Password
  response->print(F("<div class=\"form-row\"><label class=\"mqform\" for=\"mqpw_id\">MQTT Passwd</label><div class=\"input-container\"><input id=\"mqpw_id\" type=\"password\" name=\""));
  response->print(mqqtPasswdParam);
  response->print(F("\" value=\""));
  print_escaped(response, WMconfig.WMmqttPass);
  response->print(F("\" maxlength=\"64\"><div class=\"show-pass\"><input type=\"checkbox\" id=\"show_m_p\" onclick=\"togglePass('mqpw_id')\"><label for=\"show_m_p\">Show</label></div></div></div>\n"));

  // MQTT Prefix
  response->print(F("<div class=\"form-row\"><label class=\"mqform\" for=\"mqu_pf\">MQTT prefix</label><div class=\"input-container\"><input id=\"mqu_id_pref\" type=\"text\" name=\""));
  response->print(mqqtPrefixParam);
  response->print(F("\" value=\""));
  print_escaped(response, WMconfig.WMmqttPrefix);
  response->print(F("\" maxlength=\"32\" spellcheck=\"false\"></div></div>\n"));
#endif

  // SAVE Gumb
  response->print(F("<div style=\"margin-top:20px;\"><input type=\"submit\" value=\"SAVE\" accesskey=\"s\"></div>\n"));

  if (apActive == false) { 
    response->print(F("<div class=\"msg\">⚠️ Manual restart required for MQTT changes.</div>\n")); 
  }

  response->print(F("</form>\n"));

//  if (apActive == true) {
    response->print(F("<form class=\"scan-form\">\n<h3 style=\"color:#4aa3df;\">WiFi in range</h3>\n"));
    response->print(F("<div id=\"wifi-list-container\"><div style=\"color:#a0aec0; font-size:0.9rem; text-align:center; padding:10px;\">Pritisnite REFRESH za iskanje omrezij.</div></div>\n"));
    response->print(F("<a href=\"#\" class=\"scan-btn\" onclick=\"sproziInOsvezi(); return false;\">Refresh</a>\n"));
    response->print(F("</form>\n"));
//  }

  response->print(F("</div></div>\n</body></html>\n"));
}



bool write_Wifi_to_FS(const char* path) {

  char tmp[24];
  if (!fs_tmp_path(path, tmp, sizeof(tmp))) return false;

  File file = LittleFS.open(tmp, "w");
  if (!file) {
    DEBUG_PRINTLN(F("wifi.json: open for write failed"));
    return false;
  }

  JsonDocument doc;
  doc[hostNameParam] = WMconfig.WMhostName;
  doc[ssidParam]     = WMconfig.WMssid;
  doc[passParam]     = WMconfig.WMpass;
  #ifdef ENABLE_MQTT
    doc[mqqtServerParam] = WMconfig.WMmqttServer;
    doc[mqqtPortParam]   = WMconfig.WMmqttPort;
    doc[mqqtUserParam]   = WMconfig.WMmqttUser;
    doc[mqqtPasswdParam] = WMconfig.WMmqttPass;
    doc[mqqtPrefixParam] = WMconfig.WMmqttPrefix;
  #endif

  const size_t expected = measureJson(doc);
  const size_t written  = serializeJson(doc, file);
  file.flush();
  file.close();
  DEBUG_PRINTF_P("wifi.json written: %u B\n", (unsigned)written);

  if (written == 0 || written != expected || !fs_commit(tmp, path)) {
    DEBUG_PRINTLN(F("wifi.json: write failed, old file kept"));
    LittleFS.remove(tmp);
    return false;
  }

  if (apActive) {
    esp_reboot = true;
  } else {
    manual_reboot_req = true;
    notifyClients(notify_evt, notify_SAVED);
  }
  return true;
}

bool read_Wifi_from_FS() {
  if (!LittleFS.exists(wifiPath)) {
    DEBUG_PRINTLN(F("wifi.json missing"));
    return false;
  }

  File file = LittleFS.open(wifiPath, "r");
  if (!file) {
    DEBUG_PRINTLN(F("wifi.json open failed"));
    return false;
  }

  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, file);
  file.close();

  if (error) {
    DEBUG_PRINTF_P("wifi.json parse error: %s\n", error.c_str());
    return false;
  }

  copy_cstr(device_name, sizeof(device_name), doc[hostNameParam] | "");

  if (device_name[0] == '\0') copy_cstr(device_name, sizeof(device_name), softAPname);

  WMconfig.WMhostName = device_name;
  copy_cstr(WMconfig.WMssid, sizeof(WMconfig.WMssid), doc[ssidParam] | hardCode_SSID);
  copy_cstr(WMconfig.WMpass, sizeof(WMconfig.WMpass), doc[passParam] | hardCode_PASS);

  #ifdef ENABLE_MQTT
    copy_cstr(WMconfig.WMmqttServer, sizeof(WMconfig.WMmqttServer), doc[mqqtServerParam] | mqtt_server);
    WMconfig.WMmqttPort = doc[mqqtPortParam] | (uint16_t)mqtt_port;
    copy_cstr(WMconfig.WMmqttUser, sizeof(WMconfig.WMmqttUser), doc[mqqtUserParam] | mqtt_user);
    copy_cstr(WMconfig.WMmqttPass, sizeof(WMconfig.WMmqttPass), doc[mqqtPasswdParam] | mqtt_password);
    copy_cstr(WMconfig.WMmqttPrefix, sizeof(WMconfig.WMmqttPrefix), doc[mqqtPrefixParam] | mqtt_prefix);
  #endif

  DEBUG_PRINTF_P("wifi.json: SSID '%s'\n", WMconfig.WMssid);
  return (WMconfig.WMssid[0] != '\0');
}
