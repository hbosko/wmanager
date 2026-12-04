#pragma once

const IPAddress localIP(4, 4, 4, 1);
const IPAddress gatewayIP(4, 4, 4, 1);
const IPAddress subnetMask(255, 255, 255, 0);

constexpr char localIPURL[] = "http://4.4.4.1";

constexpr uint8_t MAX_CLIENTS  = 3;
constexpr uint8_t WIFI_CHANNEL = 11;

constexpr unsigned long WIFI_TIMEOUT        = 10000;
constexpr uint8_t       WIFI_AP_AFTER_TRIES = 3;
constexpr unsigned long RECONNECT_INTERVAL  = interval_1m;

unsigned long WM_loop = 0;
uint8_t AP_count      = 0;

bool apActive  = false;
bool firstBoot = false; 
bool manual_reboot_req      = false;
bool manual_reboot_req_last = false;

constexpr char mqqtPasswdParam[] = "mqpass";
constexpr char mqqtUserParam[]   = "mquser";
constexpr char mqqtServerParam[] = "mqsrv";
constexpr char mqqtPortParam[]   = "mqport";
constexpr char mqqtPrefixParam[] = "mqprefix";
constexpr char hostNameParam[]   = "hostname";
constexpr char ssidParam[]       = "ssid";
constexpr char passParam[]       = "pass";

unsigned long wifiMillis     = 0;
bool          wifi_connecting = false;
unsigned long lastTryInAp     = 0;

struct WifiManagerConfig {
  const char* WMhostName;
  uint8_t     WMport;
  char WMssid[33];
  char WMpass[65];
  #ifdef ENABLE_MQTT
    char     WMmqttServer[65];
    uint16_t WMmqttPort;
    char     WMmqttUser[34];
    char     WMmqttPass[64];
    char     WMmqttPrefix[64];
  #endif
};

WifiManagerConfig WMconfig = {};

void initWMConfigDefaults() {
  WMconfig.WMhostName = device_name;
  WMconfig.WMport     = www_port;

  copy_cstr(WMconfig.WMssid, sizeof(WMconfig.WMssid), hardCode_SSID);
  copy_cstr(WMconfig.WMpass, sizeof(WMconfig.WMpass), hardCode_PASS);

  #ifdef ENABLE_MQTT
    copy_cstr(WMconfig.WMmqttServer,  sizeof(WMconfig.WMmqttServer), mqtt_server);
    WMconfig.WMmqttPort =             mqtt_port;
    copy_cstr(WMconfig.WMmqttUser,    sizeof(WMconfig.WMmqttUser), mqtt_user);
    copy_cstr(WMconfig.WMmqttPass,    sizeof(WMconfig.WMmqttPass), mqtt_password);
    copy_cstr(WMconfig.WMmqttPrefix,  sizeof(WMconfig.WMmqttPrefix), mqtt_prefix);
  #endif
}