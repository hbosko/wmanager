#pragma once

// ---------------------------------------------------------------- helpers.h
void  initCleanBoardName();
void  init_ChipID();
void  init_esp_settings();

#if defined(ESP32)
const char* getResetReason_esp32();
#endif
int8_t getRSSIasQuality(int8_t rssi);
float  formatBytesToFloat(size_t bytes);
void   formatBytesToString(size_t bytes, char* out, size_t out_len);
void   getUptime(char* out, size_t out_len);
void   deleteFile(const char* path);
void   html_escape(const char* in, char* out, size_t out_len);
void   ip_to_cstr(const IPAddress& ip, char* out, size_t out_len);

// -------------------------------------------------------------- ESP_reboot
void esp_reboot_timer();
void heap_guard();

// ------------------------------------------------------------ WManagerCustom
void startSoftAccessPoint(const char* ap_ssid, const char* ap_pass, const IPAddress& ip, const IPAddress& gw);
void initAP_path();
void connectToWifi();
void init_CUSTOM_WIFI();
void loop_CUSTOM_WIFI();
void handle_wm_cmd(AsyncWebServerRequest* request);
void handle_wifisave(AsyncWebServerRequest* request);
void Send_AP_html(AsyncResponseStream* response);
bool write_Wifi_to_FS(const char* path);
bool read_Wifi_from_FS();

#if defined(ESP8266)
void onWifiConnect(const WiFiEventStationModeGotIP& event);
void onWifiDisconnect(const WiFiEventStationModeDisconnected& event);
#elif defined(ESP32)
void WiFiGotIP(WiFiEvent_t event, WiFiEventInfo_t info);
void WiFiStationDisconnected(WiFiEvent_t event, WiFiEventInfo_t info);
#endif

// ----------------------------------------------------------- global_login
void init_global_login();
#ifdef PASSWD_PROTECTED
void makeToken();
void tokenTimeOut();
bool session_valid(AsyncWebServerRequest* request);
String loginProcessor(const String& var);
String loginErrorProcessor(const String& var);
#endif

// -------------------------------------------------------- SVC_AsyncWebServer
void init_WEB_server();
void WIFIMANAGER_server_path();
void custom_webserver_path();

// ------------------------------------------------------------- SVC_MQTT
#ifdef ENABLE_MQTT
void   init_MQTT_async();
void   connectToMqtt();
void   MQTT_LOOP();
void   publishMqtt(const char* topic, const char* msg, size_t len = 0);
void   subscribeMqtt(const char* topic);
void   mqtt_publish_info(const char* topic);
bool   mqtt_buildTopic(char* out, size_t out_len, const char* topic);
void   onMqttConnect(bool sessionPresent);
void   onMqttDisconnect(AsyncMqttClientDisconnectReason reason);
void   onMqttPublish(uint16_t packetId);
void   onMqttSubscribe(uint16_t packetId, uint8_t qos);
void   onMqttUnsubscribe(uint16_t packetId);
void   onMqttMessage(const char* topic, char* payload, AsyncMqttClientMessageProperties properties,
                     size_t len, size_t index, size_t total);
#endif

// ------------------------------------------------------------- SVC_OTA
#ifdef ENABLE_OTA
void init_OTA(const char* ota_name);
#endif
#ifdef ENABLE_MDNS
void init_MDNS(const char* md_name);
#endif
void loop_MDNS();
void services_poll();

// ------------------------------------------------------------- SVC_FS_editor
#ifdef ENABLE_FS_Editor
void init_FS_editor();
#endif

// ------------------------------------------------------------- SVC_Scanner
void scanWifi(Print& output);
void scan_i2c(Print& output);

// ------------------------------------------------------------- SVC_Websockets
#ifdef ENABLE_webSockets
void init_webSockets();
void wsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client, AwsEventType type,
             void* arg, uint8_t* data, size_t len);
#endif

// ------------------------------------------------------------- checkpayload
void CheckPayload(const char* payload, size_t len);

// ------------------------------------------------------------- Notify / clients
void notifyClients(const char* topic, const char* msg);
void client_state();

// ------------------------------------------------------------- JSON / info
uint8_t heapFragmentation();
void    ESPinfo(Print& output);
size_t  ESPinfo_json(char* out, size_t out_len);   // no String, no heap

// ------------------------------------------------------------- firmwareUpdater
void init_firmwareUpdater();
void update_started();
void update_finished();
void update_progress(int cur, int total);
void update_error(int err);
void update_failed(const char* err);
bool fw_update(uint8_t state, const char* msg, char* out, size_t out_len);

// ------------------------------------------------------------- firmwareUpdaterHTTP
#ifdef FIRMWARE_UPDATE
void httpUpdate_init();
void httpUpdate_loop();
void CheckPayload_fw(const char* payload, size_t len);
void do_fw_upgrade(const char* server_file, bool deleteFS);
#endif

// ------------------------------------------------------------- brd_settings
const char* MODULE_TYPE(uint8_t id);
const char* MODULE_sub_TYPE(uint8_t id);
void        brd_json(Print& output);
void        init_MODULE_pins();
void        handle_esp_settings_save(AsyncWebServerRequest* request);
void        write_esp_settings(const char* path);
size_t      serialize_esp_settings(Print& output);
void        serialize_esp_settings_to_path(const char* path);
void        read_esp_settings(const char* path);

// ------------------------------------------------------------- UDP (UDP_cs.ino)
#ifdef ENABLE_UDP
void        udp_cs_init();
void        udp_load_settings();
void        udp_set_mode(uint8_t mode);
void        handleUdpSync_loop();
void        serverOn_UDP();
void        udp_send_json(Print& out);
bool        udp_is_connected();
uint16_t    udp_get_port();
const char* udp_mode_str();
uint8_t     udp_get_mode();
void        addDeviceToList(const char* ip, const char* typeData);
void        sendUdpUnicastToGroup(const char* payload, size_t len);
void        discoverSameModules();
void        udp_handle_packet(const char* packet, size_t len, const IPAddress& from, uint16_t from_port);
#endif

// ------------------------------------------------------------- MOD_esp_pin
#ifdef ENABLE_BLINK
void init_ESP_PIN();

void wifiConnectingLedStatus();
void esp_blink_mode(uint8_t pin, uint8_t mode);
void run_ESP_Blink();
void ESP_Blink_Engine(uint8_t fpin, unsigned int OnTime, unsigned int OffTime, bool isPause);
#endif
