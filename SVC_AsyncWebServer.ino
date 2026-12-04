
#include "notFound_HTML.h"
#include "brd_settings_HTML.h"

// Adds the no-cache headers the pages need (3 lines instead of 9 per handler).
static inline void no_cache(AsyncWebServerResponse* response) {
  response->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
  response->addHeader(F("Pragma"), F("no-cache"));
  response->addHeader(F("Expires"), F("-1"));
}

static inline void send_gz_page(AsyncWebServerRequest* request, const uint8_t* data, size_t len) {
  AsyncWebServerResponse* response = request->beginResponse_P(200, F("text/html"), data, len);
  response->addHeader(F("Content-Encoding"), F("gzip"));
  no_cache(response);
  request->send(response);
}

void custom_webserver_path() {
  #ifdef ENABLE_UDP
    serverOn_UDP();
  #endif
}

static void send_index_page(AsyncWebServerRequest* request) {
  const bool has_html = LittleFS.exists(F("/index.html"));
  const bool has_gz   = !has_html && LittleFS.exists(F("/index.html.gz"));

  if (has_html) {
    AsyncWebServerResponse* response = request->beginResponse(LittleFS, "/index.html", F("text/html"));
    no_cache(response);
    request->send(response);
    return;
  }
  if (has_gz) {
    AsyncWebServerResponse* response = request->beginResponse(LittleFS, "/index.html.gz", F("text/html"));
    response->addHeader(F("Content-Encoding"), F("gzip"));
    no_cache(response);
    request->send(response);
    return;
  }

  AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
  no_cache(response);
  Send_AP_html(response);
  request->send(response);
}

void init_WEB_server() {
  HTTP_enabled = 1;


  server.on(wifiPath, HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });
  server.on(esp_settings_path, HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });
  server.on("/wifi.json.tmp", HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });
  server.on("/esp.json.tmp", HTTP_ANY, [](AsyncWebServerRequest* request) { request->send(404); });

  #if include_indexHTML == 1
    server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
      remember_client(HTTP_client, request);

      if (apActive) {
        AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
        no_cache(response);
        Send_AP_html(response);
        request->send(response);
        return;
      }
      send_gz_page(request, index_html_gz, index_html_gz_len);
    });
  #else
    server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
      remember_client(HTTP_client, request);

      if (apActive) {
        AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
        no_cache(response);
        Send_AP_html(response);
        request->send(response);
        return;
      }
      send_index_page(request);
    });
  #endif

  server.on(serverURL_ESP_info, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    no_cache(response);
    ESPinfo(*response);
    request->send(response);
  });

  // board settings
  server.on(serverURL_BRD_sett_json, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    no_cache(response);
    brd_json(*response);
    request->send(response);
  });

  server.on(serverURL_BRD_sett_save, HTTP_ANY, handle_esp_settings_save);

  server.on(serverURL_BRD_sett_html, HTTP_GET, [](AsyncWebServerRequest* request) {
    remember_client(Settings_client, request);
    send_gz_page(request, brd_settings_html_gz, brd_settings_html_gz_len);
  });

  // scanners
  server.on(serverURL_scan_wifi, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    no_cache(response);
    scanWifi(*response);
    request->send(response);
  });

  server.on(serverURL_scan_i2c, HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncResponseStream* response = request->beginResponseStream(F("application/json"));
    no_cache(response);
    scan_i2c(*response);
    request->send(response);
  });

  custom_webserver_path();

  server.serveStatic("/", LittleFS, "/");

  server.onNotFound([](AsyncWebServerRequest* request) {
    remember_client(NotFound_client, request);

    if (apActive) {
      AsyncWebServerResponse* r = request->beginResponse(302, F("text/plain"), F(""));
      r->addHeader(F("Location"), localIPURL);
      r->addHeader(F("Cache-Control"), F("no-cache, no-store, must-revalidate"));
      r->addHeader(F("Connection"), F("close"));
      request->send(r);
      return;
    }

    AsyncWebServerResponse* response = request->beginResponse_P(404, F("text/html"),
                                                               notFound_html_gz, notFound_html_gz_len);
    response->addHeader(F("Content-Encoding"), F("gzip"));
    no_cache(response);
    request->send(response);

    DEBUG_PRINTF_P("404 [%s] %s\n", NotFound_client, request->url().c_str());
  });

  // server.begin() is called by setup(), after every handler is in place.
}

void WIFIMANAGER_server_path() {
  initAP_path();

  server.on(serverURL_edit_ap, HTTP_ANY, [](AsyncWebServerRequest* request) {
    remember_client(wifi_edit_client, request);

    AsyncResponseStream* response = request->beginResponseStream(F("text/html"));
    no_cache(response);
    Send_AP_html(response);
    request->send(response);
    DEBUG_PRINTLN(F("Served AP edit page"));
  });

  server.on(serverURL_ESP_cmd, HTTP_POST, handle_wm_cmd);
  server.on(serverURL_wifi_save, HTTP_POST, handle_wifisave);
}
