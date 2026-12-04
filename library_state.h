#pragma once

WiFiClient client;

AsyncWebServer            server(www_port);
DNSServer                 dnsServer;
ESPAsyncHTTPUpdateServer  updateServer;

#ifdef ENABLE_webSockets
  constexpr uint8_t WS_MAX_CLIENTS = 4;
  AsyncWebSocket ws(ws_path);
#endif

AsyncMqttClient mqttClient;

enum ClientSlot : uint8_t {
  CL_HTTP = 0, CL_LOGIN, CL_LOGOUT, CL_NOTFOUND,
  CL_WIFI_EDIT, CL_SETTINGS, CL_MQTT, CL_WS,
  CL_COUNT
};
constexpr uint8_t CLIENT_IP_LEN = 16;
struct ClientTrack {
  char ip[CLIENT_IP_LEN];
  char last[CLIENT_IP_LEN];
};
ClientTrack clients[CL_COUNT] = {};

constexpr char CLIENT_SLOT_NAME[CL_COUNT][10] = {
  "HTTP", "LOGIN", "LOGOUT", "notfound", "Wifi_edit", "BRD", "MQTT", "WS"
};

#define HTTP_client          (clients[CL_HTTP].ip)
#define HTTP_client_last     (clients[CL_HTTP].last)
#define LOGIN_client         (clients[CL_LOGIN].ip)
#define LOGIN_client_last    (clients[CL_LOGIN].last)
#define LOGOUT_client        (clients[CL_LOGOUT].ip)
#define LOGOUT_client_last   (clients[CL_LOGOUT].last)
#define NotFound_client      (clients[CL_NOTFOUND].ip)
#define NotFound_client_last (clients[CL_NOTFOUND].last)
#define wifi_edit_client     (clients[CL_WIFI_EDIT].ip)
#define wifi_edit_client_last (clients[CL_WIFI_EDIT].last)
#define Settings_client      (clients[CL_SETTINGS].ip)
#define Settings_client_last (clients[CL_SETTINGS].last)
#define MQTT_client          (clients[CL_MQTT].ip)
#define MQTT_client_last     (clients[CL_MQTT].last)
#define WS_client            (clients[CL_WS].ip)
#define WS_client_last       (clients[CL_WS].last)

uint8_t client_loged_out      = 0;
uint8_t client_loged_out_last = 0;

// --------- board type
uint8_t conf_type     = 0;
uint8_t conf_sub_type = 0;
char    custom_type[32]     = "WMANAGER";
char    custom_sub_type[32] = "wmanager";

uint32_t globalSessionToken = 0;

static inline void remember_client(char* slot, AsyncWebServerRequest* request) {
  if (slot == nullptr || request == nullptr || request->client() == nullptr) return;
  const IPAddress ip = request->client()->remoteIP();
  snprintf(slot, CLIENT_IP_LEN, "%u.%u.%u.%u",
           (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
}
