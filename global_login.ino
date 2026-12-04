#ifdef PASSWD_PROTECTED

constexpr char login_html[] PROGMEM =
  "<!DOCTYPE html><html><head><meta charset='utf-8'>"
  "<meta name='viewport' content='width=device-width,initial-scale=1'><title>Login</title>"
  "<style>:root{color-scheme:light dark;--b:#fff;--c:#f4f5f7;--t:#111;--m:#5a6472;--a:#0a7ea4}"
  "@media(prefers-color-scheme:dark){:root{--b:#12161c;--c:#1c222b;--t:#e6e9ee;--m:#93a0b1;--a:#38bdf8}}"
  "*{box-sizing:border-box}body{margin:0;background:var(--b);color:var(--t);font:15px system-ui,sans-serif;"
  "display:flex;align-items:center;justify-content:center;height:100vh}"
  "form{background:var(--c);padding:20px;border-radius:8px;width:min(340px,92vw)}"
  "h3{margin:0 0 14px;font-size:16px}input{width:100%;padding:9px;margin-bottom:10px;border:1px solid var(--m);"
  "border-radius:5px;background:var(--b);color:var(--t);font:inherit}"
  "button{width:100%;padding:10px;border:0;border-radius:5px;background:var(--a);color:#fff;font-weight:600;cursor:pointer}"
  ".e{color:#e5484d;font-size:13px;margin-bottom:10px}</style></head><body>"
  "<form method='POST' action='/login'><h3>Login</h3>%ERROR%"
  "<input name='usr' placeholder='Username' required autocomplete='username'>"
  "<input name='pswd' type='password' placeholder='Password' required autocomplete='current-password'>"
  "<button>Login</button></form></body></html>";

constexpr char login_error_html[] PROGMEM = "<div class='e'>Wrong user or password</div>";

unsigned long lastActiveSesion = 0;

void makeToken() {
  #if defined(ESP8266)
    globalSessionToken = RANDOM_REG32 % 0x7FFFFFFFu + 1u;
  #elif defined(ESP32)
    globalSessionToken = esp_random() % 0x7FFFFFFFu + 1u;
  #else
    globalSessionToken = (uint32_t)random(1, 0x7FFFFFFF);
  #endif
}

void tokenTimeOut() {
  makeToken();
  client_loged_out = 1;
}

String loginProcessor(const String& var) {
  if (var == F("ERROR")) return String();
  return String();
}

String loginErrorProcessor(const String& var) {
  if (var == F("ERROR")) return String(FPSTR(login_error_html));
  return String();
}

static bool safe_equals(const char* a, const char* b) {
  size_t la = strlen(a), lb = strlen(b);
  uint8_t diff = (uint8_t)(la ^ lb);
  for (size_t i = 0; i < lb; i++) diff |= (uint8_t)(a[i < la ? i : la] ^ b[i]);
  return diff == 0;
}

bool session_valid(AsyncWebServerRequest* request) {
  if (request == nullptr || !request->hasHeader("Cookie")) return false;

  const AsyncWebHeader* h = request->getHeader("Cookie");
  if (h == nullptr) return false;

  char needle[40];
  snprintf(needle, sizeof(needle), "esp_session=%u", (unsigned)globalSessionToken);
  const size_t needle_len = strlen(needle);

  const char* cookie = h->value().c_str();
  const char* found  = strstr(cookie, needle);
  if (found == nullptr) return false;

  const char after = found[needle_len];
  if (after != '\0' && after != ';') return false;

  client_loged_out = 0;
  return true;
}

class SecurityFilter : public AsyncWebHandler {
public:
  bool canHandle(AsyncWebServerRequest* request) override {
    if (request == nullptr) return false;
    const char* url = request->url().c_str();

    if (strcmp(url, "/login") == 0) return false;

    static const char* const guarded[] = {
      serverURL_ESP_cmd,
      serverURL_ESP_fw,
      serverURL_BRD_sett_html,
      serverURL_BRD_sett_json,
      serverURL_BRD_sett_save,
      serverURL_edit_ap,
      serverURL_wifi_save,
      serverURL_scan_wifi,
      serverURL_scan_i2c,
      wifiPath,
      "/edit",
      "/logout"
    };
    for (size_t i = 0; i < ARRAY_SIZE(guarded); i++) {
      const size_t n = strlen(guarded[i]);
      if (strncmp(url, guarded[i], n) == 0) {
        return !session_valid(request);
      }
    }
    return false;
  }

  void handleRequest(AsyncWebServerRequest* request) override {
    remember_client(LOGOUT_client, request);
    DEBUG_PRINTF_P("login required for %s\n", LOGOUT_client);
    request->send_P(200, PSTR("text/html"), login_html, loginProcessor);
  }
};

SecurityFilter globalSecurityHandler;

void init_global_login() {
  makeToken();
  server.addHandler(&globalSecurityHandler);

  server.on("/login", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send_P(200, PSTR("text/html"), login_html, loginProcessor);
  });

  server.on("/login", HTTP_POST, [](AsyncWebServerRequest* request) {
    remember_client(LOGIN_client, request);

    const char* usr = request->hasArg("usr")  ? request->arg("usr").c_str()  : nullptr;
    const char* psw = request->hasArg("pswd") ? request->arg("pswd").c_str() : nullptr;

    if (usr != nullptr && psw != nullptr &&
        safe_equals(usr, login_username) && safe_equals(psw, login_password)) {
      makeToken();
      client_loged_out = 0;

      char cookie[64];
      snprintf(cookie, sizeof(cookie), "esp_session=%u; Path=/; HttpOnly; SameSite=Lax",
               (unsigned)globalSessionToken);

      AsyncWebServerResponse* response = request->beginResponse(303);
      response->addHeader(F("Set-Cookie"), cookie);
      response->addHeader(F("Location"), "/");
      request->send(response);
      return;
    }

    request->send_P(401, PSTR("text/html"), login_html, loginErrorProcessor);
  });

  server.on("/logout", HTTP_GET, [](AsyncWebServerRequest* request) {
    client_loged_out = 1;
    makeToken();
    AsyncWebServerResponse* response = request->beginResponse(302, F("text/plain"), F("bye"));
    response->addHeader(F("Set-Cookie"), F("esp_session=; Path=/; Max-Age=0; HttpOnly"));
    response->addHeader(F("Location"), "/");
    request->send(response);
  });
}

#else

void init_global_login() {}

#endif