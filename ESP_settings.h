#pragma once

constexpr char FIRMWARE_VERSION[]   = "0.0.6";
constexpr char sketch_file[]        = "wmanager.ino";

constexpr char hardCode_SSID[]      = "SSiD";
constexpr char hardCode_PASS[]      = "Pass";
constexpr char softAP_PASS[]        = "12345678";
constexpr char login_username[]     = "admin";
constexpr char login_password[]     = "admin";

constexpr char     mqtt_server[]    = "10.10.10.10";
constexpr uint16_t mqtt_port        = 1883;
constexpr char     mqtt_user[]      = "user";
constexpr char     mqtt_password[]  = "free";
constexpr char     mqtt_prefix[]    = "WM";

int8_t SDA_pin     = -1;
int8_t SCL_pin     = -1;
int8_t Dallass_pin = -1;

constexpr uint8_t  www_port         = 80;
constexpr char     ws_path[]        = "/ws";

char device_name[20]    = "";
char softAPname[32]     = "";
char chipID_buffer[20]  = {0};

constexpr uint8_t WIFI_SCAN_MAX = 20;

constexpr char MDNS_SERVICE_NAME[] = "_wmanager";
constexpr char MDNS_PROTOCOL[]     = "_tcp";
constexpr uint16_t MDNS_PORT       = 80;

inline void init_ChipID() {
#if defined(ESP8266)
  snprintf(chipID_buffer, sizeof(chipID_buffer), "%06x", (uint32_t)ESP.getChipId());
  snprintf(softAPname, sizeof(softAPname), "ESP8266_%s", chipID_buffer);
#elif defined(ESP32)
  uint64_t mac = ESP.getEfuseMac();
  snprintf(chipID_buffer, sizeof(chipID_buffer), "%04x%08lx",
           (unsigned)(uint16_t)(mac >> 32), (unsigned long)(uint32_t)mac);
  snprintf(softAPname, sizeof(softAPname), "ESP32_%s", chipID_buffer);
#endif
}
#define chipID_str chipID_buffer

constexpr char mqtt_firmware[]        = "firmware";
constexpr char mqtt_firmware_status[] = "firmware/status";
constexpr char mqtt_announce[]        = "announce";
constexpr char mqtt_ping[]            = "ping";
constexpr char mqtt_ESPinfo[]         = "espinfo";
constexpr char mqtt_temp[]            = "temp/periodic";
constexpr char mqtt_temp_state[]      = "temp/state";
constexpr char mqtt_ads[]             = "ads/periodic";
constexpr char mqtt_ads_state[]       = "ads/state";
constexpr char mqtt_shunt[]           = "shunt/periodic";
constexpr char mqtt_shunt_state[]     = "shunt/state";
constexpr char mqtt_event[]           = "event";
constexpr char mqtt_module[]          = "module";
constexpr char mqtt_system[]          = "system";
constexpr char mqtt_pin[]             = "pin";
constexpr char mqtt_state[]           = "state";
constexpr char mqtt_subscribe[]       = "sub";
constexpr char mqtt_cmd[]             = "cmd";
constexpr char mqtt_reboot[]          = "reboot";

constexpr char esp_settings_path[]       = "/esp.json";
constexpr char wifiPath[]                = "/wifi.json";

constexpr char serverURL_BRD_sett_html[] = "/brd";
constexpr char serverURL_BRD_sett_json[] = "/brd/json";
constexpr char serverURL_BRD_sett_save[] = "/brd/save";

constexpr char serverURL_ESP_cmd[]       = "/esp/cmd";
constexpr char serverURL_ESP_info[]      = "/esp/info";
constexpr char serverURL_ESP_fw[]        = "/esp/fw";

constexpr char serverURL_scan_wifi[]     = "/scan/wifi";
constexpr char serverURL_scan_i2c[]      = "/scan/i2c";
constexpr char serverURL_scan_OneWire[]  = "/scan/1w";

constexpr char serverURL_edit_ap[]       = "/wifi/edit_ap";
constexpr char serverURL_wifi_save[]     = "/wifi/save_ap";

// UDP
constexpr char serverURL_get_HTML[]      = "/udp";
constexpr char serverURL_get_UDP[]       = "/udp/get";
constexpr char serverURL_set_UDP[]       = "/udp/set";
constexpr char serverURL_UDP_list[]      = "/udp/list";
constexpr char serverURL_UDP_discover[]  = "/udp/discover";

#define notify_evt        mqtt_event
constexpr char notify_none[]         = "B";
constexpr char notify_OK[]           = "OK";
constexpr char notify_FAILED[]       = "FAILED";
constexpr char notify_ERROR[]        = "ERROR";
constexpr char notify_RECIEVED[]     = "RECIEVED";
constexpr char notify_SAVED[]        = "SAVED!";
constexpr char notify_LCD_on[]       = "lcdon";
constexpr char notify_LCD_off[]      = "lcdoff";
constexpr char notify_LCD_dim[]      = "lcddim";
constexpr char notify_CONNECTED[]    = "CONNECTED";
constexpr char notify_DISCONNECTED[] = "DISCONNECTED";

constexpr char j_idx[]          = "idx";
constexpr char j_name[]         = "nm";
constexpr char j_temp[]         = "temp";
constexpr char j_alarm[]        = "al";
constexpr char j_hysteresis[]   = "hy";
constexpr char j_toPin[]        = "tpin";
constexpr char j_mode[]         = "mo";
constexpr char j_blink_type[]   = "blt";
constexpr char j_state[]        = "st";
constexpr char j_pin[]          = "pin";
constexpr char j_duration[]     = "dur";
constexpr char j_value[]        = "val";
constexpr char j_season[]       = "seas";
constexpr char j_what[]         = "wh";
constexpr char j_counter[]      = "cnt";
constexpr char j_read_pin[]     = "pin_r";
constexpr char j_isPause[]      = "isp";
constexpr char j_blinkEnabled[] = "ble";

constexpr char ENABLED[]        = "E";
constexpr char DISABLE[]        = "D";
constexpr char FAILED[]         = "Fail";
constexpr char n_ERROR[]        = "ER";
constexpr char n_OK[]           = "OK";
constexpr char NOT_FOUND[]      = "NF";

constexpr char ARRAY_INFO_module[]  = "module";
constexpr char ARRAY_INFO_sensors[] = "info";

constexpr char TEMP_C[]    = "C";
constexpr char TEMP_F[]    = "F";
constexpr char HUMIDITY[]  = "hum";
constexpr char PRESSURE[]  = "pres";

enum BlinkMode : uint8_t {
  blink_OFF = 0, blink_ON, blink_STANDBY, blink_WARNING, blink_ERROR, blink_CRITICAL,
  blink_OPEN, blink_CLOSE, blink_RUNNING, blink_AP_ACTIVE, blink_DISCONECTED, blink_MSG
};

bool OTA_fw_update         = false;
bool OTA_fw_update_running = false;
char FW_file_url[192]      = {0}; 
bool fw_deleteFS           = false;

constexpr unsigned long Seconds = 1000UL;

constexpr unsigned long interval_2s  = 2UL * Seconds;
constexpr unsigned long interval_5s  = 5UL * Seconds;
constexpr unsigned long interval_10s = 10UL * Seconds;
constexpr unsigned long interval_30s = 30UL * Seconds;
constexpr unsigned long interval_1m  = 60UL * Seconds;
constexpr unsigned long interval_5m  = 300UL * Seconds;
constexpr unsigned long interval_10m = 600UL * Seconds;
constexpr unsigned long interval_30m = 1800UL * Seconds;
constexpr unsigned long interval_1h  = 3600UL * Seconds;
constexpr unsigned long interval_6h  = 21600UL * Seconds;

constexpr unsigned long QTR_SECOND   = Seconds / 4;
constexpr unsigned long HALF_SECOND  = Seconds / 2;
constexpr unsigned long ONE_SECOND   = Seconds;
constexpr unsigned long TWO_SECOND   = 2UL * Seconds;
constexpr unsigned long THREE_SECOND = 3UL * Seconds;
constexpr unsigned long FOUR_SECOND  = 4UL * Seconds;
constexpr unsigned long FIVE_SECOND  = 5UL * Seconds;
constexpr unsigned long TEN_SECOND   = 10UL * Seconds;

uint32_t loop_time_2s   = 0;
uint32_t loop_time_5s   = 0;
uint32_t loop_time_10s  = 0;
uint32_t loop_time_30s  = 0;
uint32_t loop_time_5m   = 0;
uint32_t loop_time_1h   = 0;
